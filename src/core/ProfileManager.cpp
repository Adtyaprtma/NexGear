#include "ProfileManager.hpp"
#include "InputEngine.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>

namespace profiles {
namespace fs = std::filesystem;

static fs::path file() {
    const wchar_t* appdata = _wgetenv(L"APPDATA");
    return fs::path(appdata ? appdata : L".") / "NexGear" / "config.json";
}

void load() {
    std::error_code ec;
    if (!fs::exists(file(), ec)) return;
    try {
        std::ifstream in(file());
        g_app.cfg = fromJson(nlohmann::json::parse(in));
    } catch (const std::exception&) {
        // Simpan file rusak supaya tidak tertimpa default.
        fs::copy_file(file(), fs::path(file()) += ".bak", fs::copy_options::overwrite_existing, ec);
        g_app.error = "config.json rusak - disalin ke config.json.bak, memakai default";
    }
}

void save() {
    try {
        fs::create_directories(file().parent_path());
        fs::path tmp = fs::path(file()) += ".tmp";
        std::ofstream out(tmp);
        out << toJson(g_app.cfg).dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
        out.close();
        if (!out || !MoveFileExW(tmp.c_str(), file().c_str(), MOVEFILE_REPLACE_EXISTING))
            g_app.error = "Gagal menyimpan config.json";
        else g_app.error.clear();
    } catch (const std::exception&) {
        g_app.error = "Gagal menyimpan config.json";
    }
}

void select(int index) {
    if (index == g_app.active) return;
    g_app.active = index;
    engine::applySensitivity();
    g_app.logEvent("Profil aktif: " + g_app.profile().name);
    notify("Profil: " + g_app.profile().name);
}

static std::wstring pickFile(HWND owner, bool saving) {
    wchar_t path[MAX_PATH] = L"nexgear-profil.json";
    if (!saving) path[0] = 0;
    OPENFILENAMEW o{};
    o.lStructSize = sizeof o;
    o.hwndOwner = owner;
    o.lpstrFilter = L"JSON\0*.json\0";
    o.lpstrDefExt = L"json";
    o.lpstrFile = path;
    o.nMaxFile = MAX_PATH;
    o.Flags = OFN_NOCHANGEDIR | (saving ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (saving ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) ? path : L"";
}

void exportFile(HWND owner) {
    auto path = pickFile(owner, true);
    if (path.empty()) return;
    std::ofstream out{fs::path(path)};
    out << toJson(g_app.cfg).dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
    out.close();
    g_app.error = out ? "" : "Ekspor gagal";
}

void importFile(HWND owner) {
    auto path = pickFile(owner, false);
    if (path.empty()) return;
    try {
        std::ifstream in{fs::path(path)};
        Config c = fromJson(nlohmann::json::parse(in));
        int removed = stripRunActions(c);
        std::error_code ec;
        fs::copy_file(file(), fs::path(file()) += ".bak", fs::copy_options::overwrite_existing, ec);
        g_app.cfg.profiles = c.profiles;
        g_app.cfg.macros = c.macros;
        g_app.cfg.exclusions = c.exclusions;
        g_app.active = 0;
        engine::applySensitivity();
        save();
        notify(removed ? "Impor selesai, aksi Jalankan dihapus - cek makro" : "Impor selesai - cek makro");
    } catch (const std::exception&) {
        g_app.error = "File impor tidak valid";
    }
}

void runAction(const std::string& action) {
    auto [kind, arg] = splitAction(action);
    if (kind == "profile")
        for (int i = 0; i < (int)g_app.cfg.profiles.size(); i++)
            if (g_app.cfg.profiles[i].name == arg) select(i);
    if (kind == "run") {
        std::u8string u8(arg.begin(), arg.end());
        std::erase(u8, u8'"');  // "Copy as path" menyertakan tanda kutip
        ShellExecuteW(nullptr, L"open", fs::path(u8).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}

static const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

bool startsWithWindows() {
    return RegGetValueW(HKEY_CURRENT_USER, kRunKey, L"NexGear", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) ==
           ERROR_SUCCESS;
}

void setStartWithWindows(bool on) {
    LSTATUS result;
    if (on) {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring command = L"\"" + std::wstring(exe) + L"\" --tray";
        result = RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, L"NexGear", REG_SZ, command.c_str(),
                                 (DWORD)((command.size() + 1) * sizeof(wchar_t)));
    } else result = RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, L"NexGear");
    if (result != ERROR_SUCCESS) g_app.error = "Gagal mengubah Start with Windows";
}

static void CALLBACK onForeground(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG, DWORD, DWORD) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid || pid == GetCurrentProcessId()) return;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return;
    wchar_t path[MAX_PATH];
    DWORD size = MAX_PATH;
    bool ok = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);
    if (!ok) return;
    auto name = fs::path(path).filename().u8string();
    std::string exe = lower({name.begin(), name.end()});

    bool excluded = isExcluded(g_app.cfg, exe);
    if (excluded != g_app.excludedActive || (excluded && g_app.excludedExe != exe)) {
        g_app.excludedActive = excluded;
        g_app.excludedExe = excluded ? exe : "";
        if (excluded) {
            engine::stopActiveMacro();
            g_app.logEvent("Safe Mode aktif: " + exe);
            notify("Safe Mode: " + exe + " (Anti-Cheat)");
        } else {
            g_app.logEvent("Safe Mode selesai, engine aktif kembali");
        }
        engine::applySensitivity();
    }
    if (!g_app.cfg.autoProfile || excluded) return;

    int match = 0;  // profil pertama = default
    for (int i = 1; i < (int)g_app.cfg.profiles.size(); i++)
        if (lower(g_app.cfg.profiles[i].exe) == exe) match = i;
    select(match);
}

void startWatching() {
    SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, onForeground, 0, 0,
                    WINEVENT_OUTOFCONTEXT);
}
}
