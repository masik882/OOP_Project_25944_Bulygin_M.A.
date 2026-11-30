#include "Storage.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

const char* dataFile = "journal-simple.txt";
const char* oldFile = "journal.txt";

// защищаем разделитель и обратную косую черту внутри названий
void writeEscaped(std::ostream& out, const std::string& text) {
    for (char c : text) {
        if (c == '\\' || c == ';') {
            out << '\\';
        }
        if (c == '\n') {
            out << "\\n";
        } else {
            out << c;
        }
    }
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\\' && i + 1 < line.size()) {
            ++i;
            if (line[i] == 'n') {
                field += '\n';
            } else {
                field += line[i];
            }
        } else if (c == ';') {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

int readPositiveNumber(const std::string& field) {
    std::istringstream input(field);
    int number;
    char extra;
    if (!(input >> number) || number <= 0 || input >> extra) {
        throw std::invalid_argument("Ожидалось положительное целое число.");
    }
    return number;
}

// из старого формата берём имена, дисциплины и значения оценок
void readRecord(Journal& journal, const std::vector<std::string>& fields, bool oldFormat) {
    const std::string& type = fields[0];
    if (oldFormat && (type == "GROUP" || type == "TEACHER")) {
        return;
    }

    if (type == "STUDENT" && fields.size() == (oldFormat ? 5 : 3)) {
        std::string name = fields[2];
        if (oldFormat) {
            name += " " + fields[3];
        }
        journal.addStudent(name, readPositiveNumber(fields[1]));
    } else if (type == "SUBJECT" && fields.size() == 3) {
        journal.addSubject(fields[2], readPositiveNumber(fields[1]));
    } else if (type == "GRADE" && fields.size() == (oldFormat ? 8 : 4)) {
        int studentId = readPositiveNumber(fields[1]);
        int subjectId = readPositiveNumber(fields[2]);
        int value = readPositiveNumber(fields[oldFormat ? 4 : 3]);
        journal.addGrade(studentId, subjectId, value);
    } else {
        throw std::invalid_argument("Неизвестный тип записи или неверное число полей.");
    }
}

// убираем символ возврата каретки в файлах с Windows-переносами
bool readFileLine(std::istream& file, std::string& line) {
    if (!std::getline(file, line)) {
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

Journal readJournal(std::istream& file, const char* path, bool oldFormat) {
    Journal journal;
    std::string line;
    if (!readFileLine(file, line) ||
        line != (oldFormat ? "#GRADEBOOK;1" : "#GRADEBOOK;2")) {
        throw std::runtime_error(std::string("Не удалось прочитать журнал ") + path + ".");
    }

    int lineNumber = 1;
    while (readFileLine(file, line)) {
        ++lineNumber;
        if (line.empty()) {
            continue;
        }
        try {
            readRecord(journal, splitFields(line), oldFormat);
        } catch (const std::invalid_argument& error) {
            // добавляем имя файла и номер строки к сообщению об ошибке
            throw std::runtime_error(std::string("Ошибка в журнале ") + path +
                                     ", строка " + std::to_string(lineNumber) + ". " + error.what());
        }
    }

    if (file.bad()) {
        throw std::runtime_error(std::string("Ошибка чтения журнала ") + path + ".");
    }
    return journal;
}

Journal loadJournal() {
    // при первом запуске можно подхватить старый журнал
    bool hasNewFile = std::filesystem::exists(dataFile);
    const char* path = hasNewFile ? dataFile : oldFile;
    if (!hasNewFile && !std::filesystem::exists(oldFile)) {
        return Journal();
    }
    std::ifstream file(path);
    return readJournal(file, path, !hasNewFile);
}

void saveJournal(const Journal& journal) {
    // готовый файл заменяет предыдущий только после успешной записи
    auto time = std::chrono::steady_clock::now().time_since_epoch().count();
    std::string temporary = std::string(dataFile) + "." + std::to_string(time) + ".tmp";
    std::ofstream file(temporary);
    file << "#GRADEBOOK;2\n";
    for (const Student& student : journal.getStudents()) {
        file << "STUDENT;" << student.getId() << ';';
        writeEscaped(file, student.getName());
        file << '\n';
    }
    for (const Subject& subject : journal.getSubjects()) {
        file << "SUBJECT;" << subject.getId() << ';';
        writeEscaped(file, subject.getName());
        file << '\n';
    }
    for (const Grade& grade : journal.getGrades()) {
        file << "GRADE;" << grade.getStudentId() << ';' << grade.getSubjectId() << ';' << grade.getValue() << '\n';
    }
    file.close();

    std::error_code error;
    if (file) {
        std::filesystem::rename(temporary, dataFile, error);
        if (!error) {
            return;
        }
    }
    std::filesystem::remove(temporary, error);
    throw std::runtime_error(std::string("Не удалось сохранить журнал ") + dataFile + ".");
}
