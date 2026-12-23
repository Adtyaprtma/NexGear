#pragma once
#include "AppState.hpp"

namespace profiles {
void load();
void save();
void startWatching();   // ganti profil mengikuti aplikasi aktif
void select(int index);
void exportFile(HWND owner);
void importFile(HWND owner);
void runAction(const std::string& action);  // "profile:X" atau "run:path"
bool startsWithWindows();
void setStartWithWindows(bool on);
}
