// light_tests.cpp - unit tests for the pure core in light.h.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "third_party/doctest.h"

#include "../LightMonitor/light.h"

using nlohmann::json;

namespace {

Light makeLight(const std::string& id, bool on, int brightness, const std::string& name = "Lamp") {
    Light light;
    light.id = id;
    light.name = name;
    light.room = "Office";
    light.on = on;
    light.brightness = brightness;
    return light;
}

LightMap mapOf(std::initializer_list<Light> lights) {
    LightMap map;
    for (const auto& light : lights) {
        map[light.id] = light;
    }
    return map;
}

json validLightBody() {
    return {{"id", "1"}, {"name", "Red Lamp"}, {"room", "Living Room"}, {"on", true}, {"brightness", 242}};
}

}  // namespace

TEST_CASE("toPercent rounds 0-255 to the nearest 0-100") {
    CHECK(toPercent(0) == 0);
    CHECK(toPercent(1) == 0);
    CHECK(toPercent(2) == 1);
    CHECK(toPercent(128) == 50);
    CHECK(toPercent(242) == 95);
    CHECK(toPercent(254) == 100);
    CHECK(toPercent(255) == 100);
}

TEST_CASE("toPercent clamps out-of-range input") {
    CHECK(toPercent(-1) == 0);
    CHECK(toPercent(300) == 100);
}

TEST_CASE("parseLight reads a valid light and converts brightness") {
    const Light light = parseLight(validLightBody());
    CHECK(light.id == "1");
    CHECK(light.name == "Red Lamp");
    CHECK(light.room == "Living Room");
    CHECK(light.on == true);
    CHECK(light.brightness == 95);
}

TEST_CASE("parseLight throws when a field is missing") {
    for (const char* field : {"id", "name", "room", "on", "brightness"}) {
        CAPTURE(field);
        json body = validLightBody();
        body.erase(field);
        CHECK_THROWS_AS(parseLight(body), json::exception);
    }
}

TEST_CASE("parseLight throws on wrong types") {
    json body = validLightBody();
    SUBCASE("brightness as a string") { body["brightness"] = "high"; }
    SUBCASE("on as a number") { body["on"] = 1; }
    SUBCASE("id as a number") { body["id"] = 1; }
    CHECK_THROWS_AS(parseLight(body), json::exception);
}

TEST_CASE("parseLight throws on a non-object") {
    CHECK_THROWS_AS(parseLight(json::array()), json::exception);
    CHECK_THROWS_AS(parseLight(json("text")), json::exception);
}

TEST_CASE("parseLightIds treats null as no lights") {
    CHECK(parseLightIds(json(nullptr)).empty());
}

TEST_CASE("parseLightIds reads ids from the summary list") {
    const json body = json::parse(R"([{"id":"a","name":"A","room":"R"},{"id":"b","name":"B","room":"R"}])");
    CHECK(parseLightIds(body) == std::vector<std::string>{"a", "b"});
}

TEST_CASE("parseLightIds throws on a non-array or an entry without an id") {
    CHECK_THROWS_AS(parseLightIds(json::object()), json::exception);
    CHECK_THROWS_AS(parseLightIds(json::parse(R"([{"name":"A"}])")), json::exception);
}

TEST_CASE("toJson keeps the challenge's field order") {
    const std::string text = toJson(makeLight("1", true, 45, "Red Lamp")).dump();
    CHECK(text == R"({"name":"Red Lamp","id":"1","room":"Office","on":true,"brightness":45})");
}

TEST_CASE("formatAll prints an empty array when there are no lights") {
    CHECK(json::parse(formatAll(LightMap())) == json::array());
}

TEST_CASE("formatAll prints every light, sorted by id") {
    const json all = json::parse(formatAll(mapOf({makeLight("2", false, 100), makeLight("1", true, 45)})));
    REQUIRE(all.size() == 2);
    CHECK(all[0]["id"] == "1");
    CHECK(all[1]["id"] == "2");
}

TEST_CASE("diff reports nothing when nothing changed") {
    const LightMap lights = mapOf({makeLight("1", true, 45)});
    CHECK(diff(lights, lights).empty());
}

TEST_CASE("diff reports an on/off change") {
    const auto lines = diff(mapOf({makeLight("1", true, 45)}), mapOf({makeLight("1", false, 45)}));
    REQUIRE(lines.size() == 1);
    CHECK(json::parse(lines[0]) == json{{"id", "1"}, {"on", false}});
}

TEST_CASE("diff reports a brightness change") {
    const auto lines = diff(mapOf({makeLight("1", true, 45)}), mapOf({makeLight("1", true, 75)}));
    REQUIRE(lines.size() == 1);
    CHECK(json::parse(lines[0]) == json{{"id", "1"}, {"brightness", 75}});
}

TEST_CASE("diff reports on before brightness when both change") {
    const auto lines = diff(mapOf({makeLight("2", false, 100)}), mapOf({makeLight("2", true, 75)}));
    REQUIRE(lines.size() == 2);
    CHECK(json::parse(lines[0]) == json{{"id", "2"}, {"on", true}});
    CHECK(json::parse(lines[1]) == json{{"id", "2"}, {"brightness", 75}});
}

TEST_CASE("diff ignores a raw change that rounds to the same percent") {
    // Raw 242 and 243 both convert to 95%, so the parsed lights compare equal.
    Light before = parseLight(validLightBody());
    json body = validLightBody();
    body["brightness"] = 243;
    Light after = parseLight(body);
    CHECK(diff(mapOf({before}), mapOf({after})).empty());
}

TEST_CASE("diff prints the full state of a new light") {
    const Light added = makeLight("3", true, 57, "Blue Lamp");
    const auto lines = diff(LightMap(), mapOf({added}));
    REQUIRE(lines.size() == 1);
    CHECK(json::parse(lines[0]) == json::parse(toJson(added).dump()));
}

TEST_CASE("diff reports a removed light by its last known name") {
    const auto lines = diff(mapOf({makeLight("3", true, 57, "Blue Lamp")}), LightMap());
    REQUIRE(lines.size() == 1);
    CHECK(lines[0] == "Blue Lamp (3) has been removed");
}

TEST_CASE("diff ignores a rename or room change") {
    Light renamed = makeLight("1", true, 45, "New Name");
    renamed.room = "Kitchen";
    CHECK(diff(mapOf({makeLight("1", true, 45)}), mapOf({renamed})).empty());
}

TEST_CASE("diff lists changes and removals before new lights") {
    const auto lines = diff(mapOf({makeLight("a", true, 10), makeLight("c", true, 10, "Gone")}),
                            mapOf({makeLight("a", false, 10), makeLight("b", true, 10)}));
    REQUIRE(lines.size() == 3);
    CHECK(json::parse(lines[0]) == json{{"id", "a"}, {"on", false}});
    CHECK(lines[1] == "Gone (c) has been removed");
    CHECK(json::parse(lines[2])["id"] == "b");
}
