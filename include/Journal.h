#pragma once

#include <cstddef>
#include <string>
#include <vector>

// номер отличает студентов с одинаковыми именами
class Student {
public:
    // создаём студента с указанным номером и именем
    Student(int id, const std::string& name) : id_(id), name_(name) {}

    // возвращаем номер студента
    int getId() const { return id_; }
    // возвращаем имя студента
    const std::string& getName() const { return name_; }

private:
    int id_;
    std::string name_;
};

// дисциплина хранит свой номер и название
class Subject {
public:
    // создаём дисциплину с указанным номером и названием
    Subject(int id, const std::string& name) : id_(id), name_(name) {}

    // возвращаем номер дисциплины
    int getId() const { return id_; }
    // возвращаем название дисциплины
    const std::string& getName() const { return name_; }

private:
    int id_;
    std::string name_;
};

// оценка связывает студента и дисциплину по их номерам
class Grade {
public:
    // создаём оценку и связываем её со студентом и дисциплиной
    Grade(int studentId, int subjectId, int value)
        : studentId_(studentId), subjectId_(subjectId), value_(value) {}

    // возвращаем номер студента которому поставили оценку
    int getStudentId() const { return studentId_; }
    // возвращаем номер дисциплины по которой поставили оценку
    int getSubjectId() const { return subjectId_; }
    // возвращаем значение оценки
    int getValue() const { return value_; }

private:
    int studentId_;
    int subjectId_;
    int value_;
};

class Journal {
public:
    // добавляем студента и берём первый свободный номер если номер не указан
    void addStudent(const std::string& name, int id = 0);
    // добавляем дисциплину и берём первый свободный номер если номер не указан
    void addSubject(const std::string& name, int id = 0);
    // добавляем оценку студенту по указанной дисциплине
    void addGrade(int studentId, int subjectId, int value);
    // меняем оценку по её позиции начиная с нуля
    void updateGrade(std::size_t index, int value);
    // удаляем оценку по её позиции начиная с нуля
    void removeGrade(std::size_t index);
    // удаляем студента вместе с его оценками
    void removeStudent(int id);
    // удаляем дисциплину вместе с оценками по ней
    void removeSubject(int id);

    // возвращаем позицию студента или минус один если его нет
    int findStudent(int id) const;
    // возвращаем позицию дисциплины или минус один если её нет
    int findSubject(int id) const;

    // возвращаем список студентов для чтения
    const std::vector<Student>& getStudents() const { return students_; }
    // возвращаем список дисциплин для чтения
    const std::vector<Subject>& getSubjects() const { return subjects_; }
    // возвращаем список оценок для чтения
    const std::vector<Grade>& getGrades() const { return grades_; }

private:
    // убираем оценки удалённых студентов и дисциплин
    void removeUnusedGrades();
    std::vector<Student> students_;
    std::vector<Subject> subjects_;
    std::vector<Grade> grades_;
};
