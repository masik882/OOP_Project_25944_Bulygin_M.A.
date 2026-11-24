#include "Journal.h"

#include <climits>
#include <stdexcept>

int Journal::findStudent(int id) const {
    for (int i = 0; i < static_cast<int>(students_.size()); ++i) {
        if (students_[i].getId() == id) {
            return i;
        }
    }
    return -1;
}

int Journal::findSubject(int id) const {
    for (int i = 0; i < static_cast<int>(subjects_.size()); ++i) {
        if (subjects_[i].getId() == id) {
            return i;
        }
    }
    return -1;
}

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

// проверяем оценку и убеждаемся, что студент и дисциплина есть в журнале
void Journal::addGrade(int studentId, int subjectId, int value) {
    if (value < 2 || value > 5) {
        throw std::invalid_argument("Оценка должна быть от 2 до 5.");
    }
    if (findStudent(studentId) == -1) {
        throw std::invalid_argument("Студент не найден.");
    }
    if (findSubject(subjectId) == -1) {
        throw std::invalid_argument("Дисциплина не найдена.");
    }
    grades_.push_back(Grade(studentId, subjectId, value));
}

void Journal::removeStudent(int id) {
    int index = findStudent(id);
    if (index == -1) {
        throw std::invalid_argument("Студент не найден.");
    }
    students_.erase(students_.begin() + index);
    removeUnusedGrades();
}

void Journal::removeSubject(int id) {
    int index = findSubject(id);
    if (index == -1) {
        throw std::invalid_argument("Дисциплина не найдена.");
    }
    subjects_.erase(subjects_.begin() + index);
    removeUnusedGrades();
}

// при удалении студента или дисциплины убираем связанные оценки
void Journal::removeUnusedGrades() {
    std::vector<Grade> remaining;
    for (const Grade& grade : grades_) {
        if (findStudent(grade.getStudentId()) != -1 && findSubject(grade.getSubjectId()) != -1) {
            remaining.push_back(grade);
        }
    }
    grades_.swap(remaining);
}
