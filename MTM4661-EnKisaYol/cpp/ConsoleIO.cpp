// ConsoleIO.cpp — 4. Aşama
#include "ConsoleIO.h"

#include <iostream>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

namespace io {

#ifdef _WIN32
namespace {

bool isConsoleInput() {
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
}

// Konsoldan UTF-16 satır oku -> UTF-8'e çevir
bool readConsoleLineUtf8(std::string& out) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    std::wstring line;
    wchar_t buf[256];
    while (true) {
        DWORD n = 0;
        if (!ReadConsoleW(h, buf, 256, &n, nullptr) || n == 0) {
            if (line.empty()) return false;
            break;
        }
        line.append(buf, n);
        if (!line.empty() && line.back() == L'\n') break;
    }
    while (!line.empty() && (line.back() == L'\n' || line.back() == L'\r')) line.pop_back();
    if (!line.empty() && line[0] == 0x1A) return false;          // Ctrl+Z = girdi sonu

    out.clear();
    if (line.empty()) return true;
    int len = WideCharToMultiByte(CP_UTF8, 0, line.data(), static_cast<int>(line.size()),
                                  nullptr, 0, nullptr, nullptr);
    out.resize(static_cast<size_t>(len));
    WideCharToMultiByte(CP_UTF8, 0, line.data(), static_cast<int>(line.size()),
                        &out[0], len, nullptr, nullptr);
    return true;
}

} // namespace
#endif

void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

bool readLine(std::istream& in, std::string& out) {
#ifdef _WIN32
    if (&in == &std::cin && isConsoleInput()) {
        std::cout.flush();
        return readConsoleLineUtf8(out);
    }
#endif
    if (!std::getline(in, out)) return false;
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
}

} // namespace io
