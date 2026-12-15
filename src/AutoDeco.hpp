#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace ul::deco {
    struct Style {
        std::vector<int> ids;       // object IDs to place (filtered against the allow-list)
        float density = 0.5f;       // 0..1 chance per candidate spot
        float minScale = 0.25f;
        float maxScale = 0.7f;
        bool top = true;
        bool bottom = false;
        bool sides = false;
        bool rotate = false;
        int colorChannel = 0;       // 0 = leave default
        std::vector<std::string> palette; // suggestion only, shown to the user
        std::string notes;
    };

    std::vector<int> allowedIds();
    Style styleFromSettings();
    void sanitize(Style& style);
    int apply(LevelEditorLayer* editor, Style const& style);
}
