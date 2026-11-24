#pragma once

#include <string>
#include <vector>

// номер отличает студентов с одинаковыми именами
class Student {
public:
    Student(int id, const std::string& name) : id_(id), name_(name) {}

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }

private:
    int id_;
    std::string name_;
};

// дисциплина хранит свой номер и название
class Subject {
public:
    Subject(int id, const std::string& name) : id_(id), name_(name) {}

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }

private:
    int id_;
    std::string name_;
};

// оценка связывает студента и дисциплину по их номерам
class Grade {
public:
    Grade(int studentId, int subjectId, int value)
        : studentId_(studentId), subjectId_(subjectId), value_(value) {}

    int getStudentId() const { return studentId_; }
    int getSubjectId() const { return subjectId_; }
    int getValue() const { return value_; }

private:
    int studentId_;
    int subjectId_;
    int value_;
};

class Journal {
public:
    // без номера журнал назначает его сам, из файла берётся сохранённый номер
    void addStudent(const std::string& name, int id = 0);
    void addSubject(const std::string& name, int id = 0);
    void addGrade(int studentId, int subjectId, int value);
    void removeStudent(int id);
    void removeSubject(int id);

    // поиск возвращает позицию в списке или -1
    int findStudent(int id) const;
    int findSubject(int id) const;

    const std::vector<Student>& getStudents() const { return students_; }
    const std::vector<Subject>& getSubjects() const { return subjects_; }
    const std::vector<Grade>& getGrades() const { return grades_; }

private:
    void removeUnusedGrades();
    std::vector<Student> students_;
    std::vector<Subject> subjects_;
    std::vector<Grade> grades_;
};

Journal loadJournal();
void saveJournal(const Journal& journal);
