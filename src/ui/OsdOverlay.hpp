#pragma once
#include <windows.h>
#include <string>

namespace osd {
void create(HINSTANCE instance);
void show(const std::string& utf8);
}
