#pragma once

#include <string>

// настраиваем вывод текста в консоли
void initConsole();
// читаем строку и возвращаем false если ввод закончился
bool readLine(std::string& line);
