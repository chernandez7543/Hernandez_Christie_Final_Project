production.cpp
#include "production.hpp"
#include <algorithm>
#include <sstream>

namespace {
bool finished(const Shot& shot) {
    return std::all_of(shot.complete.begin(), shot.complete.end(), [](bool done) { return done; });
}

bool validDay(int day) { return day >= 1 && day <= 365; }

std::string trailingText(std::istringstream& input) {
    std::string text;
    std::getline(input >> std::ws, text);
    const auto end = text.find_last_not_of(" \t\r");
    if (end != std::string::npos) text.resize(end + 1);
    return text;
}

bool noMore(std::istringstream& input) {
    return (input >> std::ws).eof();
}
}

void ReviewWorkflow::submit(const std::string& id, ShotCatalog& catalog, std::ostream& out) {
    Shot& shot = catalog.at(id);
    if (shot.review != ReviewStatus::Open) {
        out << "Error: " << id << " is already queued or reviewed.\n";
    } else if (!finished(shot)) {
        out << "Error: finish all tasks before submitting " << id << ".\n";
    } else {
        pending.push(id);
        shot.review = ReviewStatus::Queued;
        out << "Queued " << id << ".\n";
    }
}

void ReviewWorkflow::reviewNext(ShotCatalog& catalog, std::ostream& out) {
    if (pending.empty()) {
        out << "No shots waiting for review.\n";
        return;
    }
    const auto& id = pending.front();
    Shot& shot = catalog.at(id);
    shot.review = ReviewStatus::Reviewed;
    out << "Reviewed " << id << ' ' << shot.title << ".\n";
    pending.pop();
}

void ProductionTracker::complete(const std::string& id, const std::string& task, std::ostream& out) {
    Shot& shot = catalog.at(id);
    const auto match = std::find(taskNames.begin(), taskNames.end(), task);
    if (match == taskNames.end()) {
        out << "Error: unknown task " << task << ".\n";
        return;
    }
    const auto index = static_cast<std::size_t>(match - taskNames.begin());
    if (shot.review != ReviewStatus::Open || shot.complete[index]) {
        out << "Error: task already complete or shot submitted.\n";
        return;
    }
    for (auto before : graph.prerequisites(index)) {
        if (!shot.complete[before]) {
            out << "Error: complete " << taskNames[before] << " before " << task << ".\n";
            return;
        }
    }

    changes.emplace(id, index);
    shot.complete[index] = true;
    out << "Completed " << id << ' ' << task << ".\n";
    if (finished(shot)) out << id << " is ready for review.\n";
}

void ProductionTracker::undo(std::ostream& out) {
    while (!changes.empty()) {
        const auto& [id, task] = changes.top();
        Shot& shot = catalog.at(id);
        if (shot.review == ReviewStatus::Open) {
            shot.complete[task] = false;
            out << "Undid " << id << ' ' << taskNames[task] << ".\n";
            changes.pop();
            return;
        }
        // Submission locks a shot's production tasks.
        changes.pop();
    }
    out << "No task completions to undo.\n";
}

void ProductionTracker::nextTask(std::ostream& out) const {
    using Candidate = std::tuple<int, std::string, std::size_t>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> ready;
    for (const auto& id : catalog.shotIds()) {
        const Shot& shot = catalog.at(id);
        if (shot.review != ReviewStatus::Open) continue;
        for (std::size_t task = 0; task < taskNames.size(); ++task) {
            if (!shot.complete[task] && graph.ready(task, shot.complete)) {
                ready.emplace(shot.day, id, task);
            }
        }
    }
    if (ready.empty()) {
        out << "No production tasks ready.\n";
        return;
    }
    const auto& [day, id, task] = ready.top();
    out << "Next task " << id << ' ' << taskNames[task] << " (day " << day << ").\n";
}

void ProductionTracker::deadlines(int firstDay, std::ostream& out) const {
    struct Entry {
        const std::string* id;
        int day;
    };
    std::vector<Entry> sorted;
    for (const auto& id : catalog.shotIds()) sorted.push_back({&id, catalog.at(id).day});

    // Stable insertion sort preserves entry order for equal deadlines.
    for (std::size_t index = 1; index < sorted.size(); ++index) {
        const Entry entry = sorted[index];
        auto position = index;
        while (position > 0 && sorted[position - 1].day > entry.day) {
            sorted[position] = sorted[position - 1];
            --position;
        }
        sorted[position] = entry;
    }

    // Binary search finds the first day greater than or equal to firstDay.
    std::size_t low = 0, high = sorted.size();
    while (low < high) {
        const auto middle = low + (high - low) / 2;
        if (sorted[middle].day < firstDay) low = middle + 1;
        else high = middle;
    }
    if (low == sorted.size()) out << "No matching deadlines.\n";
    for (auto index = low; index < sorted.size(); ++index) {
        out << "Day " << sorted[index].day << ' ' << *sorted[index].id << '\n';
    }
}

void ProductionTracker::list(std::ostream& out) const {
    if (catalog.shotIds().empty()) out << "No shots.\n";
    for (const auto& id : catalog.shotIds()) {
        const Shot& shot = catalog.at(id);
        out << id << ' ' << shot.title << " | day " << shot.day << " | ";
        if (shot.review == ReviewStatus::Reviewed) out << "reviewed";
        else if (shot.review == ReviewStatus::Queued) out << "queued";
        else if (finished(shot)) out << "ready for review";
        else out << "in progress";
        out << '\n';
    }
}

void ProductionTracker::help(std::ostream& out) {
    out << "scene ID SEQUENCE TITLE     Create a scene\n"
        << "add ID SCENE DAY TITLE      Add a shot (day 1-365)\n"
        << "list | outline              Show shots or the film hierarchy\n"
        << "scenes [PREFIX]              Browse scene titles (case-sensitive)\n"
        << "tasks | next                 Show task order or earliest ready task\n"
        << "complete ID TASK | undo      Complete or undo a production task\n"
        << "submit ID | review           Queue a shot or review the oldest\n"
        << "revise ID NOTE               Save the next revision note\n"
        << "revisions ID FIRST LAST      Show an inclusive revision range\n"
        << "deadlines DAY                List deadlines on or after DAY\n"
        << "help | quit                   Show commands or exit\n";
}

bool ProductionTracker::execute(const std::string& line, std::ostream& out) {
    std::istringstream input(line);
    std::string command, id, scene, sequence, task;
    int day = 0;
    const auto invalid = [&out] { out << "Error: invalid input. Type help for command formats.\n"; };
    const auto knownShot = [&] {
        if (catalog.contains(id)) return true;
        out << "Error: unknown shot " << id << ".\n";
        return false;
    };

    if (!(input >> command)) return true;
    if (command == "quit" && noMore(input)) return false;

    if (command == "scene") {
        if (!(input >> id >> sequence)) {
            invalid();
        } else {
            const auto title = trailingText(input);
            if (title.empty()) invalid();
            else if (!sceneIds.insert(id).second) out << "Error: duplicate scene " << id << ".\n";
            else {
                outline.addScene(sequence, id, title);
                sceneIndex.add(title, id);
                out << "Added scene " << id << ".\n";
            }
        }
    } else if (command == "add") {
        if (!(input >> id >> scene >> day) || !validDay(day) ||
            (input.peek() != ' ' && input.peek() != '\t')) {
            invalid();
        } else {
            const auto title = trailingText(input);
            if (title.empty()) invalid();
            else if (sceneIds.count(scene) == 0) out << "Error: unknown scene " << scene << ".\n";
            else if (!catalog.add(id, title, day)) out << "Error: duplicate shot " << id << ".\n";
            else {
                outline.addShot(scene, id);
                out << "Added shot " << id << ".\n";
            }
        }
    } else if (command == "complete") {
        if (!(input >> id >> task) || !noMore(input)) invalid();
        else if (knownShot()) complete(id, task, out);
    } else if (command == "submit") {
        if (!(input >> id) || !noMore(input)) invalid();
        else if (knownShot()) review.submit(id, catalog, out);
    } else if (command == "revise") {
        if (!(input >> id)) invalid();
        else {
            const auto note = trailingText(input);
            if (note.empty()) invalid();
            else if (knownShot()) {
                const auto number = catalog.at(id).revisions.add(note, random);
                out << "Saved " << id << " revision " << number << ".\n";
            }
        }
    } else if (command == "revisions") {
        int first = 0, last = 0;
        if (!(input >> id >> first >> last) || !noMore(input) || first < 1 || last < first) invalid();
        else if (knownShot()) {
            bool found = false;
            catalog.at(id).revisions.range(first, last, [&](std::size_t number, const std::string& note) {
                out << "Revision " << number << ' ' << note << '\n';
                found = true;
            });
            if (!found) out << "No matching revisions.\n";
        }
    } else if (command == "deadlines") {
        if (!(input >> day) || !noMore(input) || !validDay(day)) invalid();
        else deadlines(day, out);
    } else if (command == "scenes") {
        bool found = false;
        sceneIndex.matching(trailingText(input), [&](const std::string& title, const std::string& sceneId) {
            out << sceneId << ' ' << title << '\n';
            found = true;
        });
        if (!found) out << "No matching scenes.\n";
    } else if (!noMore(input)) {
        invalid();
    } else if (command == "tasks") {
        const auto order = graph.order();
        if (order.size() != taskNames.size()) out << "Error: task dependencies contain a cycle.\n";
        else {
            out << "Task order";
            for (auto index : order) out << ' ' << taskNames[index];
            out << '\n';
        }
    } else if (command == "list") list(out);
    else if (command == "outline") outline.show(catalog, out);
    else if (command == "undo") undo(out);
    else if (command == "review") review.reviewNext(catalog, out);
    else if (command == "next") nextTask(out);
    else if (command == "help") help(out);
    else invalid();
    return true;
}
