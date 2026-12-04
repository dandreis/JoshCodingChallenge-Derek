// light.h - Light state, conversion and change detection.
//
// Everything here is pure (no I/O), so the rules for what gets printed can be
// unit-tested without a running simulator.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "third_party/json.hpp"

struct Light {
    std::string id;
    std::string name;
    std::string room;
    bool on = false;
    int brightness = 0;  // percent, 0-100 (the API uses 0-255)
};

// Keyed by id. Sorted, so output order is the same on every run.
using LightMap = std::map<std::string, Light>;

// Converts an API brightness (0-255) to a percentage (0-100), rounding to
// nearest. Out-of-range input is clamped.
int toPercent(int raw);

// Reads the light ids from a GET /lights response. A null body means the hub
// has no lights. Throws nlohmann::json::exception on any other non-array or on
// an entry without a string "id".
std::vector<std::string> parseLightIds(const nlohmann::json& body);

// Builds a Light from a GET /lights/{id} response. Throws
// nlohmann::json::exception if a field is missing or has the wrong type.
Light parseLight(const nlohmann::json& body);

// Full state of one light, fields in the order the challenge shows.
nlohmann::ordered_json toJson(const Light& light);

// The initial output: every light as one JSON array.
std::string formatAll(const LightMap& lights);

// The lines to print for the change from `before` to `after`, in order:
// removals and on/brightness changes in id order, then new lights.
std::vector<std::string> diff(const LightMap& before, const LightMap& after);
