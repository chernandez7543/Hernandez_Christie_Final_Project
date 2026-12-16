shot_catalog.hpp

#pragma once
#include "indexes.hpp"
#include <array>
#include <list>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

inline constexpr std::array<const char*, 3> taskNames{"layout", "animation", "lighting"};
using Completion = std::array<bool, taskNames.size()>;

enum class ReviewStatus { Open, Queued, Reviewed };

struct Shot {
    std::string title;
    int day;
    Completion complete{};
    ReviewStatus review = ReviewStatus::Open;
    RevisionHistory revisions;

    Shot(const std::string& title, int day) : title(title), day(day) {}
};

class ShotCatalog {
    std::list<std::string> order;
    std::unordered_map<std::string, Shot> shots;

public:
    bool add(const std::string& id, const std::string& title, int day) {
        if (id.empty() || title.empty() || !shots.try_emplace(id, title, day).second) {
            return false;
        }
        try {
            order.push_back(id);
        } catch (...) {
            shots.erase(id);
            throw;
        }
        return true;
    }

    const auto& shotIds() const { return order; }
    const Shot& at(const std::string& id) const { return shots.at(id); }
    Shot& at(const std::string& id) { return shots.at(id); }
    bool contains(const std::string& id) const { return shots.find(id) != shots.end(); }
};

class ProjectOutline {
    struct Scene {
        std::string id, title;
        std::list<std::string> shots;
    };
    struct Sequence {
        std::string name;
        std::vector<Scene> scenes;
    };
    std::vector<Sequence> sequences;

public:
    void addScene(const std::string& sequence, const std::string& id, const std::string& title) {
        for (auto& branch : sequences) {
            if (branch.name == sequence) {
                branch.scenes.push_back({id, title, {}});
                return;
            }
        }
        sequences.push_back({sequence, {{id, title, {}}}});
    }

    bool addShot(const std::string& sceneId, const std::string& shotId) {
        for (auto& sequence : sequences) {
            for (auto& scene : sequence.scenes) {
                if (scene.id == sceneId) {
                    scene.shots.push_back(shotId);
                    return true;
                }
            }
        }
        return false;
    }

    void show(const ShotCatalog& catalog, std::ostream& out) const {
        out << "Film\n";
        for (const auto& sequence : sequences) {
            out << "  Sequence " << sequence.name << '\n';
            for (const auto& scene : sequence.scenes) {
                out << "    Scene " << scene.id << ' ' << scene.title << '\n';
                for (const auto& id : scene.shots) {
                    out << "      " << id << ' ' << catalog.at(id).title << '\n';
                }
            }
        }
    }
};
