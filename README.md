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

## Тесты и покрытие

Тесты написаны на GoogleTest.

Тесты проверяют журнал, отчёты, меню, ошибки чтения и записи и консольный ввод Windows. Сценарии меню используют временные папки.

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Для замера покрытия нужно использовать чистую папку сборки и GCC. Команда `gcov` должна быть из той же версии GCC, что и `g++`. Для примера ниже также нужен Ninja.

```bash
cmake -S . -B build-coverage -G Ninja -DCMAKE_CXX_COMPILER=g++ -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
cmake --build build-coverage
ctest --test-dir build-coverage --output-on-failure
cmake -DBUILD_DIR=build-coverage -P tests/CheckCoverage.cmake
```

Скрипт показывает покрытие исполняемых строк из `src/` и `include/` и возвращает ошибку, если оно ниже 100%. В тесте Windows ответы консоли подменяются, а преобразование текста из UTF-16 в UTF-8 выполняет штатная функция Windows.

## Файлы проекта

- `include/Journal.h` и `src/Journal.cpp` содержат классы журнала и правила работы со списками.
- `include/Reports.h` и `src/Reports.cpp` содержат классы отчётов и расчёт успеваемости.
- `src/main.cpp` содержит меню и ввод команд.
- `src/TextFileStorage.cpp` читает и записывает журнал.
- `include/Console.h` и `src/Console.cpp` обеспечивают ввод русского текста в Windows.
- `tests/` содержит модульные тесты, сценарии для меню и скрипт проверки покрытия.
