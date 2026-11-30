#pragma once

#include "Journal.h"

#include <iosfwd>

Journal readJournal(std::istream& file, const char* path, bool oldFormat);
Journal loadJournal();
void saveJournal(const Journal& journal);
