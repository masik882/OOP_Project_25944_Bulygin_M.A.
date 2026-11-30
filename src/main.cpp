#include "Console.h"
#include "Journal.h"
#include "Reports.h"
#include "Storage.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

// читаем строку целиком, чтобы проверить, что в ней одно число
bool readNumber(const std::string& prompt, int& number) {
    std::cout << prompt;
    std::string line;
    if (!readLine(line)) {
        return false;
    }

    std::istringstream input(line);
    char extra;
    if (!(input >> number) || input >> extra) {
        throw std::invalid_argument("Введите целое число.");
    }
    return true;
}

bool readName(const std::string& prompt, std::string& name) {
    std::cout << prompt;
    if (!readLine(name)) {
        return false;
    }
    std::size_t first = name.find_first_not_of(" \t\r");
    if (first != std::string::npos) {
        std::size_t last = name.find_last_not_of(" \t\r");
        name = name.substr(first, last - first + 1);
    }
    return true;
}

void showStudents(const Journal& journal) {
    if (journal.getStudents().empty()) {
        std::cout << "Список студентов пуст.\n";
    }
    for (const Student& student : journal.getStudents()) {
        std::cout << student.getId() << ". " << student.getName() << '\n';
    }
}

void showSubjects(const Journal& journal) {
    if (journal.getSubjects().empty()) {
        std::cout << "Список дисциплин пуст.\n";
    }
    for (const Subject& subject : journal.getSubjects()) {
        std::cout << subject.getId() << ". " << subject.getName() << '\n';
    }
}

bool addStudent(Journal& journal) {
    std::string name;
    if (!readName("Имя и фамилия: ", name)) {
        return false;
    }

    journal.addStudent(name);
    return true;
}

bool addSubject(Journal& journal) {
    std::string name;
    if (!readName("Название дисциплины: ", name)) {
        return false;
    }

    journal.addSubject(name);
    return true;
}

int selectStudent(const Journal& journal) {
    showStudents(journal);
    int id;
    if (journal.getStudents().empty() || !readNumber("Номер студента: ", id)) {
        return -1;
    }
    if (journal.findStudent(id) == -1) {
        throw std::invalid_argument("Студент не найден.");
    }
    return id;
}

int selectSubject(const Journal& journal) {
    showSubjects(journal);
    int id;
    if (journal.getSubjects().empty() || !readNumber("Номер дисциплины: ", id)) {
        return -1;
    }
    if (journal.findSubject(id) == -1) {
        throw std::invalid_argument("Дисциплина не найдена.");
    }
    return id;
}

bool removeStudent(Journal& journal) {
    int id = selectStudent(journal);
    if (id == -1) {
        return false;
    }
    journal.removeStudent(id);
    return true;
}

bool removeSubject(Journal& journal) {
    int id = selectSubject(journal);
    if (id == -1) {
        return false;
    }
    journal.removeSubject(id);
    return true;
}

// оценку можно выставить только существующему студенту по выбранной дисциплине
bool addGrade(Journal& journal) {
    int student = selectStudent(journal);
    if (student == -1) {
        return false;
    }
    int subject = selectSubject(journal);
    if (subject == -1) {
        return false;
    }

    int value;
    if (!readNumber("Оценка (от 2 до 5): ", value)) {
        return false;
    }
    journal.addGrade(student, subject, value);
    return true;
}

void showReport(const Journal& journal) {
    int studentId = selectStudent(journal);
    if (studentId != -1) {
        StudentReport report(journal, studentId);
        report.print(std::cout);
    }
}

void printMenu() {
    std::cout << "\n1. Список студентов\n"
                 "2. Добавить студента\n"
                 "3. Удалить студента\n"
                 "4. Список дисциплин\n"
                 "5. Добавить дисциплину\n"
                 "6. Удалить дисциплину\n"
                 "7. Выставить оценку\n"
                 "8. Отчёт об успеваемости\n"
                 "0. Выход\n";
}

void runJournal() {
    initConsole();
    std::cout << "Электронный журнал\n";

    Journal journal = loadJournal();

    while (std::cin) {
        printMenu();
        bool changed = false;
        try {
            int choice;
            if (!readNumber("Выберите пункт: ", choice) || choice == 0) {
                return;
            }
            switch (choice) {
                case 1: showStudents(journal); break;
                case 2: changed = addStudent(journal); break;
                case 3: changed = removeStudent(journal); break;
                case 4: showSubjects(journal); break;
                case 5: changed = addSubject(journal); break;
                case 6: changed = removeSubject(journal); break;
                case 7: changed = addGrade(journal); break;
                case 8: showReport(journal); break;
                default: throw std::invalid_argument("Такого пункта нет.");
            }
        } catch (const std::invalid_argument& error) {
            // после ошибки ввода возвращаемся в меню
            std::cout << "Ошибка: " << error.what() << '\n';
        }
        if (changed) {
            saveJournal(journal);
        }
    }
}

int main() {
    try {
        runJournal();
    } catch (const std::exception& error) {
        // ошибка файла прерывает работу журнала
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
