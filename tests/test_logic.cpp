#undef NDEBUG
#include <cassert>
#include <cstdio>
#include "Logic.hpp"

int main() {
    assert((*parseCombo("Ctrl+Shift+a") == std::vector<int>{0x11, 0x10, 'A'}));
    assert((*parseCombo("F12") == std::vector<int>{0x7B}));
    assert(!parseCombo("") && !parseCombo("Ctrl+") && !parseCombo("F25") && !parseCombo("Fx") && !parseCombo("hello"));
    assert(isBounce(1030, 1000, 60) && !isBounce(1100, 1000, 60) && !isBounce(5, 0, 60));

    Config c;
    c.vid = 0x1234;
    c.names[deviceId(false, 0x1234, 1)] = "Mouse Kantor";
    c.lightMode = true;
    c.accent = {0.1f, 0.2f, 0.3f};
    c.uiScale = 1.2f;
    c.kbVid = 0x4321;
    c.exclusions = {"cs2.exe", "VALORANT-Win64-Shipping.exe"};
    c.profiles.push_back({"Code", "Code.exe"});
    c.profiles[1].map[1] = "Ctrl+C";
    c.profiles[1].keys["F9"] = "run:x.exe";
    c.macros["x"] = {{'A', true, 10}, {'A', false, 9999}};
    Config d = fromJson(toJson(c));
    assert(d.kbVid == 0x4321 && !sourceKey("Shift"));
    assert(isExcluded(d, "CS2.EXE") && isExcluded(d, "valorant-win64-shipping.exe") && !isExcluded(d, "notepad.exe"));
    assert(d.lightMode && d.accent == c.accent && d.uiScale == c.uiScale);
    assert(d.names == c.names && deviceId(true, 1, 2) != deviceId(false, 1, 2));
    Config legacy = fromJson(nlohmann::json::parse(R"({"vid":1,"pid":2,"deviceName":"Lama"})"));
    assert(legacy.names[deviceId(false, 1, 2)] == "Lama");
    assert(d.vid == 0x1234 && d.profiles.size() == 2 && d.profiles[1].map[1] == "Ctrl+C");
    assert(d.macros["x"].size() == 2 && d.macros["x"][1].delayMs == 5000);
    assert(fromJson(nlohmann::json::object()).profiles.size() == 1);
    bool threw = false;
    try { fromJson(nlohmann::json{{"vid", "abc"}}); } catch (const std::exception&) { threw = true; }
    assert(threw);
    assert(validAction("hold:x", c) && validAction("profile:Code", c) && validAction("block", c));
    assert(!validAction("", c) && !validAction("toggle:nihil", c) && !validAction("run:", c));
    assert(sourceKey("F9") == 0x78 && !sourceKey("Esc") && !sourceKey("Ctrl") && !sourceKey("Ctrl+C"));
    assert(stripRunActions(d) == 1 && d.profiles[1].keys["F9"].empty());
    Config old = fromJson(nlohmann::json::parse(R"({"profiles":[{"map":["a","b","c"],"layer":["","",""]}]})"));
    assert(old.profiles[0].map[2] == "a" && old.profiles[0].map[4] == "c" && old.profiles[0].map[0].empty());
    std::puts("OK");
}
