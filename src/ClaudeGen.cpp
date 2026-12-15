#include "ClaudeGen.hpp"
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    constexpr auto SYSTEM_PROMPT =
        "You are the decoration planner inside a Geometry Dash level editor mod. "
        "The user describes how they want their level to look. Reply with ONE JSON object and nothing else: "
        "{\"objects\":[int ids chosen ONLY from the allowed list],"
        "\"density\":0.05-1.0,\"min_scale\":0.1-1.0,\"max_scale\":0.1-1.5,"
        "\"placement\":[any of \"top\",\"bottom\",\"sides\"],"
        "\"rotate\":true|false,\"color_channel\":0-999 (0 = default),"
        "\"palette\":[up to 5 hex colors like \"#FF8A1F\" that suit the theme],"
        "\"notes\":\"one short sentence about the look you chose\"}";

    EventListener<web::WebTask>& listener() {
        static EventListener<web::WebTask> l;
        return l;
    }

    std::string stripToJson(std::string const& text) {
        auto a = text.find('{');
        auto b = text.rfind('}');
        if (a == std::string::npos || b == std::string::npos || b < a) return "";
        return text.substr(a, b - a + 1);
    }
}

namespace ul::gen {
    void generate(std::string const& prompt, int solidCount, float levelLength, Callback cb) {
        auto key = Mod::get()->getSettingValue<std::string>("api-key");
        if (key.empty()) return cb(false, {}, "Add your Anthropic API key in the mod settings.");
        if (prompt.empty()) return cb(false, {}, "Type a description of the look first.");

        std::string allowed;
        for (int id : deco::allowedIds()) allowed += (allowed.empty() ? "" : ",") + std::to_string(id);

        auto userMsg = fmt::format(
            "Allowed object ids: [{}]\nLevel: {} solid blocks, about {:.0f} units long.\nWanted look: {}",
            allowed, solidCount, levelLength, prompt
        );

        auto body = fmt::format(
            R"({{"model":{},"max_tokens":700,"system":{},"messages":[{{"role":"user","content":{}}}]}})",
            matjson::Value(Mod::get()->getSettingValue<std::string>("model")).dump(),
            matjson::Value(std::string(SYSTEM_PROMPT)).dump(),
            matjson::Value(userMsg).dump()
        );

        web::WebRequest req;
        req.header("x-api-key", key);
        req.header("anthropic-version", "2023-06-01");
        req.header("content-type", "application/json");
        req.bodyString(body);
        req.timeout(std::chrono::seconds(60));

        listener().bind([cb](web::WebTask::Event* e) {
            auto res = e->getValue();
            if (!res) return;
            if (!res->ok()) {
                return cb(false, {}, fmt::format("Claude request failed ({}).", res->code()));
            }
            auto outer = res->json();
            if (outer.isErr()) return cb(false, {}, "Unreadable response from Claude.");
            auto text = outer.unwrap()["content"][0]["text"].asString().unwrapOr("");
            auto parsed = matjson::parse(stripToJson(text));
            if (parsed.isErr()) return cb(false, {}, "Claude did not return a usable style.");
            auto j = parsed.unwrap();

            deco::Style s;
            if (j.contains("objects") && j["objects"].isArray()) {
                for (auto const& v : j["objects"].asArray().unwrap()) {
                    if (auto n = v.asInt()) s.ids.push_back(static_cast<int>(n.unwrap()));
                }
            }
            s.density = static_cast<float>(j["density"].asDouble().unwrapOr(0.5));
            s.minScale = static_cast<float>(j["min_scale"].asDouble().unwrapOr(0.25));
            s.maxScale = static_cast<float>(j["max_scale"].asDouble().unwrapOr(0.7));
            s.rotate = j["rotate"].asBool().unwrapOr(false);
            s.colorChannel = static_cast<int>(j["color_channel"].asInt().unwrapOr(0));
            s.notes = j["notes"].asString().unwrapOr("");
            s.top = s.bottom = s.sides = false;
            if (j.contains("placement") && j["placement"].isArray()) {
                for (auto const& v : j["placement"].asArray().unwrap()) {
                    auto p = v.asString().unwrapOr("");
                    if (p == "top") s.top = true;
                    if (p == "bottom") s.bottom = true;
                    if (p == "sides") s.sides = true;
                }
            }
            if (j.contains("palette") && j["palette"].isArray()) {
                for (auto const& v : j["palette"].asArray().unwrap()) {
                    s.palette.push_back(v.asString().unwrapOr(""));
                }
            }
            deco::sanitize(s);
            cb(true, s, s.notes);
        });
        listener().setFilter(req.post("https://api.anthropic.com/v1/messages"));
    }
}
