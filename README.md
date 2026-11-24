# Электронный журнал успеваемости

Консольная программа для ведения списков студентов и дисциплин, выставления оценок от 2 до 5 и просмотра отчёта об успеваемости.

## Сборка и запуск

Через g++, из папки проекта:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o gradebook.exe
./gradebook.exe
```

Через CMake:

```bash
# сборка программы в папку build
cmake -S . -B build
cmake --build build
```

## Файлы проекта

- `include/Journal.h` и `src/Journal.cpp` содержат классы журнала и правила работы со списками.
- `include/Reports.h` и `src/Reports.cpp` содержат классы отчётов и расчёт успеваемости.
- `src/main.cpp` содержит меню и ввод команд.
- `src/TextFileStorage.cpp` читает и записывает журнал.
- `include/Console.h` и `src/Console.cpp` обеспечивают ввод русского текста в Windows.
