// Logika murni tanpa Windows API, supaya bisa dites di mana saja.
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"

constexpr int kButtons = 7, kWheelUp = 5;  // indeks >= kWheelUp tidak punya event "lepas"
inline const char* const kButtonNames[kButtons] = {"Left", "Right", "Middle", "Back", "Forward", "WheelUp", "WheelDown"};

struct Step { int vk = 0; bool down = false; int delayMs = 0; };
struct Profile {
    std::string name = "Default", exe;
    std::string map[kButtons], layer[kButtons];  // "", "block", "layer", "sniper", "macro:X", "hold:X", "toggle:X", "profile:X", "run:path", "Ctrl+C"
    std::map<std::string, std::string> keys;  // remap keyboard: "F1" -> aksi
    float sens = 1.0f, sniper = 0.45f;
};
// Satu receiver combo memakai VID/PID sama untuk mouse dan keyboard, jadi jenisnya ikut jadi kunci.
inline std::string deviceId(bool keyboard, int vid, int pid) {
    return (keyboard ? "k:" : "m:") + std::to_string(vid) + ":" + std::to_string(pid);
}

struct Config {
    int vid = 0, pid = 0;
    std::map<std::string, std::string> names;  // nama buatan user per perangkat, kunci dari deviceId()
    int kbVid = 0, kbPid = 0;
    bool autoProfile = true, clickGuard = true;
    int guardMs = 60;
    bool lightMode = false, showBanner = true;
    std::array<float, 3> accent{0.93f, 0.11f, 0.14f};
    float uiScale = 1.0f;
    std::vector<std::string> exclusions;
    std::vector<Profile> profiles{Profile{}};
    std::map<std::string, std::vector<Step>> macros;
};

inline std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

inline bool isExcluded(const Config& c, const std::string& exe) {
    if (exe.empty()) return false;
    std::string low = lower(exe);
    return std::any_of(c.exclusions.begin(), c.exclusions.end(),
                       [&](const std::string& item) { return !item.empty() && lower(item) == low; });
}

// "Ctrl+Shift+A" -> virtual key code Windows. nullopt kalau ada bagian yang tidak dikenal.
inline std::optional<std::vector<int>> parseCombo(const std::string& text) {
    static const std::map<std::string, int> named{
        {"ctrl",0x11},{"shift",0x10},{"alt",0x12},{"win",0x5B},{"enter",0x0D},{"esc",0x1B},
        {"tab",0x09},{"space",0x20},{"backspace",0x08},{"delete",0x2E},{"insert",0x2D},
        {"home",0x24},{"end",0x23},{"pageup",0x21},{"pagedown",0x22},{"left",0x25},{"up",0x26},
        {"right",0x27},{"down",0x28},{"playpause",0xB3},{"nexttrack",0xB0},{"prevtrack",0xB1},
        {"volumemute",0xAD},{"volumedown",0xAE},{"volumeup",0xAF},
        {"=",0xBB},{"+",0xBB},{"-",0xBD}};
    std::vector<int> keys;
    size_t start = 0;
    while (true) {
        size_t plus = text.find('+', start);
        std::string part = lower(text.substr(start, plus - start));
        std::erase(part, ' ');
        if (auto it = named.find(part); it != named.end()) keys.push_back(it->second);
        else if (part.size() == 1 && std::isalnum((unsigned char)part[0]))
            keys.push_back(std::toupper((unsigned char)part[0]));
        else if ((part.size() == 2 || part.size() == 3) && part[0] == 'f' &&
                 std::all_of(part.begin() + 1, part.end(), [](unsigned char c) { return std::isdigit(c); }) &&
                 std::stoi(part.substr(1)) >= 1 && std::stoi(part.substr(1)) <= 24)
            keys.push_back(0x70 + std::stoi(part.substr(1)) - 1);
        else return std::nullopt;
        if (plus == std::string::npos) return keys;
        start = plus + 1;
    }
}

// Switch yang aus mengirim "down" lagi beberapa ms setelah "up".
inline bool isBounce(unsigned long now, unsigned long lastUp, int guardMs) {
    return lastUp != 0 && now - lastUp < (unsigned long)guardMs;
}

// "hold:Copy" -> {"hold", "Copy"}; aksi tanpa awalan -> {"", aksi}
inline std::pair<std::string, std::string> splitAction(const std::string& a) {
    for (const char* kind : {"macro", "hold", "toggle", "profile", "run"})
        if (a.rfind(std::string(kind) + ":", 0) == 0) return {kind, a.substr(std::string(kind).size() + 1)};
    return {"", a};
}

// Aksi tidak valid berarti tombol dibiarkan bekerja normal.
inline bool validAction(const std::string& a, const Config& c) {
    auto [kind, arg] = splitAction(a);
    if (kind == "macro" || kind == "hold" || kind == "toggle") return c.macros.count(arg) > 0;
    if (kind == "profile")
        return std::any_of(c.profiles.begin(), c.profiles.end(), [&](auto& p) { return p.name == arg; });
    if (kind == "run") return !arg.empty();
    return a == "block" || a == "layer" || a == "sniper" || parseCombo(a).has_value();
}

// Tombol keyboard sumber remap. Esc, Ctrl, Alt ditolak supaya kill switch tidak bisa rusak.
inline int sourceKey(const std::string& name) {
    auto k = parseCombo(name);
    if (!k || k->size() != 1) return 0;
    int vk = (*k)[0];
    return vk == 0x1B || vk == 0x10 || vk == 0x11 || vk == 0x12 ? 0 : vk;
}

inline nlohmann::json toJson(const Config& c) {
    nlohmann::json j{{"vid", c.vid}, {"pid", c.pid}, {"names", c.names}, {"kbVid", c.kbVid}, {"kbPid", c.kbPid}, {"autoProfile", c.autoProfile},
                     {"clickGuard", c.clickGuard}, {"guardMs", c.guardMs}, {"exclusions", c.exclusions},
                     {"lightMode", c.lightMode}, {"showBanner", c.showBanner}, {"accent", c.accent}, {"uiScale", c.uiScale},
                     {"profiles", nlohmann::json::array()}, {"macros", nlohmann::json::object()}};
    for (auto& p : c.profiles) {
        nlohmann::json q{{"name", p.name}, {"exe", p.exe}, {"keys", p.keys}, {"sens", p.sens}, {"sniper", p.sniper}};
        for (int i = 0; i < kButtons; i++) {
            q["map"][kButtonNames[i]] = p.map[i];
            q["layer"][kButtonNames[i]] = p.layer[i];
        }
        j["profiles"].push_back(q);
    }
    for (auto& [name, steps] : c.macros) {
        auto& a = j["macros"][name] = nlohmann::json::array();
        for (auto& s : steps) a.push_back({s.vk, s.down, s.delayMs});
    }
    return j;
}

// Melempar exception kalau tipe data salah; pemanggil yang menangani.
inline Config fromJson(const nlohmann::json& j) {
    Config c;
    c.vid = j.value("vid", 0);
    c.pid = j.value("pid", 0);
    c.names = j.value("names", c.names);
    c.kbVid = j.value("kbVid", 0);
    c.kbPid = j.value("kbPid", 0);
    // config lama: satu nama per jenis -> pindahkan ke perangkat yang sedang dipasang
    auto migrate = [&](const char* field, bool keyboard, int vid, int pid) {
        std::string old = j.value(field, "");
        if (!old.empty() && vid) c.names.emplace(deviceId(keyboard, vid, pid), old);
    };
    migrate("deviceName", false, c.vid, c.pid);
    migrate("kbName", true, c.kbVid, c.kbPid);
    c.autoProfile = j.value("autoProfile", true);
    c.clickGuard = j.value("clickGuard", true);
    c.guardMs = std::clamp(j.value("guardMs", 60), 10, 200);
    c.lightMode = j.value("lightMode", false);
    c.showBanner = j.value("showBanner", true);
    c.accent = j.value("accent", c.accent);
    for (float& v : c.accent) v = std::clamp(v, 0.0f, 1.0f);
    c.uiScale = std::clamp(j.value("uiScale", 1.0f), 0.8f, 1.4f);
    c.exclusions = j.value("exclusions", std::vector<std::string>{});
    c.profiles.clear();
    for (auto& q : j.value("profiles", nlohmann::json::array())) {
        Profile p;
        p.name = q.value("name", "Profil");
        p.exe = q.value("exe", "");
        auto read = [&](const char* field, std::string* out) {
            const auto m = q.value(field, nlohmann::json::object());
            for (int i = 0; i < kButtons; i++)
                if (m.is_array()) {  // format v1: [Middle, Back, Forward]
                    if (i >= 2 && i <= 4) out[i] = m.at(i - 2).get<std::string>();
                } else out[i] = m.value(kButtonNames[i], "");
        };
        read("map", p.map);
        read("layer", p.layer);
        p.keys = q.value("keys", std::map<std::string, std::string>{});
        p.sens = std::clamp(q.value("sens", 1.0f), 0.1f, 3.0f);
        p.sniper = std::clamp(q.value("sniper", 0.45f), 0.1f, 1.0f);
        c.profiles.push_back(p);
    }
    if (c.profiles.empty()) c.profiles.push_back({});
    const auto macros = j.value("macros", nlohmann::json::object());
    for (auto& [name, a] : macros.items())
        for (auto& s : a)
            c.macros[name].push_back({s.at(0).get<int>(), s.at(1).get<bool>(),
                                      std::clamp(s.at(2).get<int>(), 0, 5000)});
    return c;
}

// Config dari orang lain tidak boleh bisa menjalankan program.
inline int stripRunActions(Config& c) {
    int removed = 0;
    auto strip = [&](std::string& a) { if (splitAction(a).first == "run") { a.clear(); removed++; } };
    for (auto& p : c.profiles) {
        for (int i = 0; i < kButtons; i++) { strip(p.map[i]); strip(p.layer[i]); }
        for (auto& [key, a] : p.keys) strip(a);
    }
    return removed;
}
