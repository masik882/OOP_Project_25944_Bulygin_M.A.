#include "Console.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

// настраиваем вывод русского текста в консоли
void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

// читаем строку из консоли или из перенаправленного ввода
bool readLine(std::string& line) {
    std::cout.flush();
    if (!std::cin) {
        return false;
    }
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(input, &mode)) {
        // читаем русский текст из консоли и переводим его в utf-8
        std::wstring wide;
        wchar_t buffer[256];
        do {
            DWORD count = 0;
            if (!ReadConsoleW(input, buffer, 256, &count, nullptr) || count == 0) {
                std::cin.setstate(std::ios::eofbit | std::ios::failbit);
                return false;
            }
            wide.append(buffer, count);
            if (wide.front() == L'\x1a') {
                std::cin.setstate(std::ios::eofbit | std::ios::failbit);
                return false;
            }
        } while (wide.back() != L'\n');

        while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r')) {
            wide.pop_back();
        }

        int length = static_cast<int>(wide.size());
        int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, nullptr, 0, nullptr, nullptr);
        line.resize(size);
        if (size > 0) {
            WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, line.data(), size, nullptr, nullptr);
        }
        return true;
    }
#endif
    return static_cast<bool>(std::getline(std::cin, line));
}
