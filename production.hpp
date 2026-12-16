production.hpp

#pragma once
#include "shot_catalog.hpp"
#include <functional>
#include <queue>
#include <stack>
#include <tuple>
#include <unordered_set>

class TaskGraph {
    static constexpr std::size_t count = taskNames.size();
    std::array<std::vector<std::size_t>, count> outgoing;
    std::array<std::vector<std::size_t>, count> incoming;

    void addEdge(std::size_t from, std::size_t to) {
        outgoing[from].push_back(to);
        incoming[to].push_back(from);
    }

public:
    TaskGraph() {
        addEdge(0, 1);
        addEdge(1, 2);
    }

    const auto& prerequisites(std::size_t task) const { return incoming.at(task); }

    bool ready(std::size_t task, const Completion& complete) const {
        for (auto before : prerequisites(task)) {
            if (!complete[before]) return false;
        }
        return true;
    }

    std::vector<std::size_t> order() const {
        std::array<std::size_t, count> indegree{};
        std::queue<std::size_t> available;
        for (std::size_t task = 0; task < count; ++task) {
            indegree[task] = incoming[task].size();
            if (indegree[task] == 0) available.push(task);
        }

        std::vector<std::size_t> sorted;
        while (!available.empty()) {
            const auto task = available.front();
            available.pop();
            sorted.push_back(task);
            for (auto next : outgoing[task]) {
                if (--indegree[next] == 0) available.push(next);
            }
        }
        return sorted;
    }
};

class ReviewWorkflow {
    std::queue<std::string> pending;

public:
    void submit(const std::string& id, ShotCatalog& catalog, std::ostream& out);
    void reviewNext(ShotCatalog& catalog, std::ostream& out);
};

class ProductionTracker {
    ShotCatalog catalog;
    ProjectOutline outline;
    ReviewWorkflow review;
    SceneIndex sceneIndex;
    TaskGraph graph;
    std::unordered_set<std::string> sceneIds;
    std::stack<std::pair<std::string, std::size_t>> changes;
    std::mt19937 random{210};

    void complete(const std::string& id, const std::string& task, std::ostream& out);
    void undo(std::ostream& out);
    void nextTask(std::ostream& out) const;
    void deadlines(int firstDay, std::ostream& out) const;
    void list(std::ostream& out) const;

public:
    bool execute(const std::string& line, std::ostream& out);
    static void help(std::ostream& out);
};
