#include "Journal.h"

#include <climits>
#include <stdexcept>

namespace {

// проверяем что оценка находится в диапазоне от 2 до 5
void validateGradeValue(int value) {
    if (value < 2 || value > 5) {
        throw std::invalid_argument("Оценка должна быть от 2 до 5.");
    }
}

}  // namespace

// ищем позицию студента по его номеру
int Journal::findStudent(int id) const {
    for (int i = 0; i < static_cast<int>(students_.size()); ++i) {
        if (students_[i].getId() == id) {
            return i;
        }
    }
    return -1;
}

// ищем позицию дисциплины по её номеру
int Journal::findSubject(int id) const {
    for (int i = 0; i < static_cast<int>(subjects_.size()); ++i) {
        if (subjects_[i].getId() == id) {
            return i;
        }
    }
    return -1;
}

// проверяем имя и номер перед добавлением студента
void Journal::addStudent(const std::string& name, int id) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Поле не может быть пустым.");
    }
    if (id == 0) {
        // новому студенту даём номер больше всех занятых
        for (const Student& student : students_) {
            if (student.getId() > id) {
                id = student.getId();
            }
        }
        if (id == INT_MAX) {
            throw std::invalid_argument("Не удалось назначить номер студента.");
        }
        ++id;
    } else if (id < 0 || findStudent(id) != -1) {
        throw std::invalid_argument("Недопустимый или повторяющийся номер студента.");
    }

    students_.push_back(Student(id, name));
}

// проверяем название и номер перед добавлением дисциплины
void Journal::addSubject(const std::string& name, int id) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Поле не может быть пустым.");
    }
    if (id == 0) {
        for (const Subject& subject : subjects_) {
            if (subject.getId() > id) {
                id = subject.getId();
            }
        }
        if (id == INT_MAX) {
            throw std::invalid_argument("Не удалось назначить номер дисциплины.");
        }
        ++id;
    } else if (id < 0 || findSubject(id) != -1) {
        throw std::invalid_argument("Недопустимый или повторяющийся номер дисциплины.");
    }

    subjects_.push_back(Subject(id, name));
}

// добавляем оценку после проверки студента и дисциплины
void Journal::addGrade(int studentId, int subjectId, int value) {
    validateGradeValue(value);
    if (findStudent(studentId) == -1) {
        throw std::invalid_argument("Студент не найден.");
    }
    if (findSubject(subjectId) == -1) {
        throw std::invalid_argument("Дисциплина не найдена.");
    }
    grades_.push_back(Grade(studentId, subjectId, value));
}

// меняем значение оценки по её позиции в журнале
void Journal::updateGrade(std::size_t index, int value) {
    if (index >= grades_.size()) {
        throw std::invalid_argument("Оценка не найдена.");
    }
    validateGradeValue(value);
    // оставляем студента и дисциплину прежними
    const Grade& grade = grades_[index];
    grades_[index] = Grade(grade.getStudentId(), grade.getSubjectId(), value);
}

// удаляем одну оценку по её позиции в журнале
void Journal::removeGrade(std::size_t index) {
    if (index >= grades_.size()) {
        throw std::invalid_argument("Оценка не найдена.");
    }
    grades_.erase(grades_.begin() + static_cast<std::vector<Grade>::difference_type>(index));
}

// удаляем студента и все его оценки
void Journal::removeStudent(int id) {
    int index = findStudent(id);
    if (index == -1) {
        throw std::invalid_argument("Студент не найден.");
    }
    students_.erase(students_.begin() + index);
    removeUnusedGrades();
}

// удаляем дисциплину и все оценки по ней
void Journal::removeSubject(int id) {
    int index = findSubject(id);
    if (index == -1) {
        throw std::invalid_argument("Дисциплина не найдена.");
    }
    subjects_.erase(subjects_.begin() + index);
    removeUnusedGrades();
}

// оставляем оценки у которых есть студент и дисциплина
void Journal::removeUnusedGrades() {
    std::vector<Grade> remaining;
    for (const Grade& grade : grades_) {
        if (findStudent(grade.getStudentId()) != -1 && findSubject(grade.getSubjectId()) != -1) {
            remaining.push_back(grade);
        }
    }
    grades_.swap(remaining);
}
