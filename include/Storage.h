#pragma once

#include "Journal.h"

#include <iosfwd>

// читаем журнал из открытого потока
Journal readJournal(std::istream& file, const char* path);
// загружаем журнал из рабочей папки
Journal loadJournal();
// сохраняем журнал в текстовый файл
void saveJournal(const Journal& journal);
