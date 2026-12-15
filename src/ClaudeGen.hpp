#pragma once
#include "AutoDeco.hpp"
#include <functional>
#include <string>

// Claude Gen: describe how you want the level to look; Claude turns that into
// Auto Deco style parameters. Claude never places arbitrary objects - it only
// picks from the allow-listed deco IDs and the numeric knobs in deco::Style.
namespace ul::gen {
    using Callback = std::function<void(bool ok, deco::Style style, std::string message)>;
    void generate(std::string const& prompt, int solidCount, float levelLength, Callback cb);
}
