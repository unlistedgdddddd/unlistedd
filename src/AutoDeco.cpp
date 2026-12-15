#include "AutoDeco.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <sstream>

using namespace geode::prelude;

namespace ul::deco {
    std::vector<int> allowedIds() {
        std::vector<int> out;
        std::stringstream ss(Mod::get()->getSettingValue<std::string>("deco-ids"));
        std::string part;
        while (std::getline(ss, part, ',')) {
            try { out.push_back(std::stoi(part)); } catch (...) {}
        }
        if (out.empty()) out = {1, 40};
        return out;
    }

    Style styleFromSettings() {
        Style s;
        s.ids = allowedIds();
        s.density = static_cast<float>(Mod::get()->getSettingValue<double>("deco-density"));
        return s;
    }

    void sanitize(Style& s) {
        auto allowed = allowedIds();
        std::erase_if(s.ids, [&](int id) {
            return std::find(allowed.begin(), allowed.end(), id) == allowed.end();
        });
        if (s.ids.empty()) s.ids = allowed;
        s.density = std::clamp(s.density, 0.02f, 1.f);
        s.minScale = std::clamp(s.minScale, 0.1f, 1.f);
        s.maxScale = std::clamp(s.maxScale, s.minScale, 1.5f);
        s.colorChannel = std::clamp(s.colorChannel, 0, 999);
        if (!s.top && !s.bottom && !s.sides) s.top = true;
    }

    int apply(LevelEditorLayer* editor, Style const& style) {
        if (!editor || !editor->m_objects) return 0;
        Style s = style;
        sanitize(s);

        // 1. map the layout: every solid block, on a 30-unit grid
        std::set<std::pair<int, int>> solids;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (!obj || obj->m_objectType != GameObjectType::Solid) continue;
            if (obj->m_isNoTouch) continue; // skip our own earlier deco
            auto p = obj->getPosition();
            solids.insert({static_cast<int>(std::floor(p.x / 30.f)), static_cast<int>(std::floor(p.y / 30.f))});
        }

        // 2. walk the exposed faces and place deco
        int cap = static_cast<int>(Mod::get()->getSettingValue<int64_t>("max-objects"));
        std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<float> unit(0.f, 1.f);
        int placed = 0;

        auto spawn = [&](float x, float y, float rot, float scale) {
            int id = s.ids[rng() % s.ids.size()];
            auto obj = editor->createObject(id, {x, y}, true);
            if (!obj) return;
            obj->updateCustomScaleX(scale);
            obj->updateCustomScaleY(scale);
            if (rot != 0.f) obj->setRotation(rot);
            if (s.colorChannel > 0 && obj->m_baseColor) obj->m_baseColor->m_colorID = s.colorChannel;
            obj->m_isNoTouch = true; // deco must never affect gameplay
            placed++;
        };

        for (auto [cx, cy] : solids) {
            if (placed >= cap) break;
            float bx = cx * 30.f + 15.f;
            float by = cy * 30.f + 15.f;
            auto free = [&](int dx, int dy) { return !solids.count({cx + dx, cy + dy}); };
            auto pickScale = [&] { return s.minScale + unit(rng) * (s.maxScale - s.minScale); };
            auto jitter = [&](float scale) { return (unit(rng) - .5f) * (30.f - 30.f * scale); };
            auto spin = [&] { return s.rotate ? 90.f * static_cast<float>(rng() % 4) : 0.f; };

            if (s.top && free(0, 1) && unit(rng) <= s.density) {
                float sc = pickScale();
                spawn(bx + jitter(sc), by + 15.f + 15.f * sc, spin(), sc);
            }
            if (s.bottom && free(0, -1) && unit(rng) <= s.density) {
                float sc = pickScale();
                spawn(bx + jitter(sc), by - 15.f - 15.f * sc, spin(), sc);
            }
            if (s.sides) {
                if (free(1, 0) && unit(rng) <= s.density) {
                    float sc = pickScale();
                    spawn(bx + 15.f + 15.f * sc, by + jitter(sc), spin(), sc);
                }
                if (free(-1, 0) && unit(rng) <= s.density) {
                    float sc = pickScale();
                    spawn(bx - 15.f - 15.f * sc, by + jitter(sc), spin(), sc);
                }
            }
        }
        return placed;
    }
}
