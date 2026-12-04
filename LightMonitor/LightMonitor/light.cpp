// light.cpp - see light.h.
#include "light.h"

#include <algorithm>

namespace {

const int kJsonIndent = 4;

std::string format(const nlohmann::ordered_json& value) {
    return value.dump(kJsonIndent);
}

}  // namespace

int toPercent(int raw) {
    const int clamped = std::min(std::max(raw, 0), 255);
    return (clamped * 100 + 127) / 255;  // integer round-to-nearest
}

std::vector<std::string> parseLightIds(const nlohmann::json& body) {
    std::vector<std::string> ids;
    if (body.is_null()) {
        return ids;  // the simulator returns null, not [], when it has no lights
    }
    if (!body.is_array()) {
        throw nlohmann::json::type_error::create(302, "light list is not an array", &body);
    }
    for (const auto& entry : body) {
        ids.push_back(entry.at("id").get<std::string>());
    }
    return ids;
}

Light parseLight(const nlohmann::json& body) {
    Light light;
    light.id = body.at("id").get<std::string>();
    light.name = body.at("name").get<std::string>();
    light.room = body.at("room").get<std::string>();
    light.on = body.at("on").get<bool>();
    light.brightness = toPercent(body.at("brightness").get<int>());
    return light;
}

nlohmann::ordered_json toJson(const Light& light) {
    return {
        {"name", light.name},
        {"id", light.id},
        {"room", light.room},
        {"on", light.on},
        {"brightness", light.brightness},
    };
}

std::string formatAll(const LightMap& lights) {
    auto all = nlohmann::ordered_json::array();
    for (const auto& entry : lights) {
        all.push_back(toJson(entry.second));
    }
    return format(all);
}

std::vector<std::string> diff(const LightMap& before, const LightMap& after) {
    std::vector<std::string> lines;

    for (const auto& entry : before) {
        const Light& old = entry.second;
        const auto found = after.find(entry.first);
        if (found == after.end()) {
            lines.push_back(old.name + " (" + old.id + ") has been removed");
            continue;
        }
        const Light& now = found->second;
        if (now.on != old.on) {
            lines.push_back(format({{"id", now.id}, {"on", now.on}}));
        }
        if (now.brightness != old.brightness) {
            lines.push_back(format({{"id", now.id}, {"brightness", now.brightness}}));
        }
    }

    for (const auto& entry : after) {
        if (before.find(entry.first) == before.end()) {
            lines.push_back(format(toJson(entry.second)));
        }
    }

    return lines;
}
