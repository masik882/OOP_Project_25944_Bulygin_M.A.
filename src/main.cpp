#include "Console.h"
#include "Journal.h"
#include "Reports.h"
#include "Storage.h"

#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>

// выводим подсказку и читаем одно целое число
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

// читаем имя или название и убираем пробелы по краям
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

// показываем номера и имена студентов
void showStudents(const Journal& journal) {
    if (journal.getStudents().empty()) {
        std::cout << "Список студентов пуст.\n";
    }
    for (const Student& student : journal.getStudents()) {
        std::cout << student.getId() << ". " << student.getName() << '\n';
    }
}

// показываем номера и названия дисциплин
void showSubjects(const Journal& journal) {
    if (journal.getSubjects().empty()) {
        std::cout << "Список дисциплин пуст.\n";
    }
    for (const Subject& subject : journal.getSubjects()) {
        std::cout << subject.getId() << ". " << subject.getName() << '\n';
    }
}

// запрашиваем имя и добавляем студента
bool addStudent(Journal& journal) {
    std::string name;
    if (!readName("Имя и фамилия: ", name)) {
        return false;
    }

    journal.addStudent(name);
    return true;
}

// запрашиваем название и добавляем дисциплину
bool addSubject(Journal& journal) {
    std::string name;
    if (!readName("Название дисциплины: ", name)) {
        return false;
    }

    journal.addSubject(name);
    return true;
}

// показываем список и проверяем введённый номер студента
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

// показываем список и проверяем введённый номер дисциплины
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

// просим выбрать студента и удаляем его из журнала
bool removeStudent(Journal& journal) {
    int id = selectStudent(journal);
    if (id == -1) {
        return false;
    }
    journal.removeStudent(id);
    return true;
}

// просим выбрать дисциплину и удаляем её из журнала
bool removeSubject(Journal& journal) {
    int id = selectSubject(journal);
    if (id == -1) {
        return false;
    }
    journal.removeSubject(id);
    return true;
}

// запрашиваем студента и дисциплину и выставляем оценку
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

// показываем оценки по выбранной дисциплине и возвращаем позицию выбранной оценки
std::optional<std::size_t> selectGrade(const Journal& journal) {
    const int studentId = selectStudent(journal);
    if (studentId == -1) {
        return std::nullopt;
    }
    const int subjectId = selectSubject(journal);
    if (subjectId == -1) {
        return std::nullopt;
    }

    // запоминаем позиции подходящих оценок в общем списке журнала
    std::vector<std::size_t> matches;
    const std::vector<Grade>& grades = journal.getGrades();
    for (std::size_t index = 0; index < grades.size(); ++index) {
        const Grade& grade = grades[index];
        if (grade.getStudentId() == studentId && grade.getSubjectId() == subjectId) {
            matches.push_back(index);
            std::cout << matches.size() << ". " << grade.getValue() << '\n';
        }
    }
    if (matches.empty()) {
        std::cout << "По этой дисциплине пока нет оценок.\n";
        return std::nullopt;
    }

    int number;
    if (!readNumber("Номер оценки в списке: ", number)) {
        return std::nullopt;
    }
    if (number < 1 || static_cast<std::size_t>(number) > matches.size()) {
        throw std::invalid_argument("Оценка не найдена.");
    }
    return matches[static_cast<std::size_t>(number - 1)];
}

// запрашиваем новое значение для выбранной оценки
bool editGrade(Journal& journal) {
    const std::optional<std::size_t> index = selectGrade(journal);
    int value;
    if (!index || !readNumber("Новая оценка (от 2 до 5): ", value)) {
        return false;
    }
    journal.updateGrade(*index, value);
    return true;
}

// просим выбрать оценку и удаляем её
bool deleteGrade(Journal& journal) {
    const std::optional<std::size_t> index = selectGrade(journal);
    if (!index) {
        return false;
    }
    journal.removeGrade(*index);
    return true;
}

// печатаем отчёт по выбранному студенту
void showReport(const Journal& journal) {
    int studentId = selectStudent(journal);
    if (studentId != -1) {
        StudentReport report(journal, studentId);
        report.print(std::cout);
    }
}

// показываем список команд журнала
void printMenu() {
    std::cout << "\n1. Список студентов\n"
                 "2. Добавить студента\n"
                 "3. Удалить студента\n"
                 "4. Список дисциплин\n"
                 "5. Добавить дисциплину\n"
                 "6. Удалить дисциплину\n"
                 "7. Выставить оценку\n"
                 "8. Отчёт об успеваемости\n"
                 "9. Изменить оценку\n"
                 "10. Удалить оценку\n"
                 "0. Выход\n";
}

// загружаем журнал и обрабатываем команды до выхода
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
                case 9: changed = editGrade(journal); break;
                case 10: changed = deleteGrade(journal); break;
                default: throw std::invalid_argument("Такого пункта нет.");
            }
        } catch (const std::invalid_argument& error) {
            // после ошибки ввода возвращаемся в меню
            std::cout << "Ошибка: " << error.what() << '\n';
        }
        if (changed) {
            // сохраняем журнал после успешного изменения
            saveJournal(journal);
        }
    }
}

// запускаем консольный журнал и сообщаем об ошибках работы с файлом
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
