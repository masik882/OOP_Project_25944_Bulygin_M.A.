# Электронный журнал успеваемости

Программа для ведения списков студентов и дисциплин, выставления, изменения и удаления оценок, а также просмотра отчётов об успеваемости. Оценки задаются целыми числами от 2 до 5. Есть консольный и графический режимы.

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

## Графический интерфейс Qt

На вкладках «Студенты» и «Дисциплины» можно добавлять и удалять записи. Чтобы выставить оценку, на вкладке «Оценки» выберите студента, дисциплину и значение, затем нажмите «Выставить оценку».

Для сборки нужен Qt 6 Widgets, собранный тем же набором инструментов, что и проект. Пример для Windows, Visual Studio 2026 и версии Qt для MSVC x64. Укажите свой путь к Qt.

```powershell
$qt = 'C:/Qt/6.8.3/msvc2022_64'
cmake -S . -B build/qt -G 'Visual Studio 18 2026' -A x64 -DBUILD_QT_GUI=ON "-DQt6_ROOT=$qt"
cmake --build build/qt --config Release --target gradebook_gui
& "$qt/bin/windeployqt.exe" --release build/qt/Release/gradebook_gui.exe
```

Программа читает и сохраняет журнал в `journal-simple.txt` в текущей рабочей папке. Откройте `gradebook_gui.exe` из Проводника или запустите его из доступной для записи папки. Для работы с существующим журналом запускайте оба режима из папки с его файлом, по одному за раз. Если `journal-simple.txt` отсутствует, программа начинает работу с пустым журналом и создаёт файл при первом сохранении.

## Тесты и покрытие

Тесты написаны на GoogleTest.

Тесты проверяют журнал, отчёты, меню, ошибки чтения и записи и консольный ввод Windows. Сценарии меню проверяют изменение и удаление выбранной оценки среди одинаковых, а также обработку ошибочного или прерванного ввода. Тесты меню используют временные папки.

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
- `src/gui/JournalWindow.cpp` содержит графический интерфейс Qt Widgets.
- `src/TextFileStorage.cpp` читает и записывает журнал.
- `include/Console.h` и `src/Console.cpp` обеспечивают ввод русского текста в Windows.
- `tests/` содержит модульные тесты, сценарии для меню и скрипт проверки покрытия.
