#pragma once

#include "Journal.h"

#include <iosfwd>

// шаблонный метод печатает заголовок и передаёт вывод содержимого наследнику
class Report {
public:
    // позволяем правильно удалить отчёт через указатель на базовый класс
    virtual ~Report() = default;
    // печатаем заголовок и содержимое отчёта
    void print(std::ostream& out) const;

protected:
    // задаём способ печати содержимого для наследников
    virtual void printBody(std::ostream& out) const = 0;
};

// отчёт с оценками и средним баллом одного студента
class StudentReport : public Report {
public:
    // создаём отчёт для студента с указанным номером
    StudentReport(const Journal& journal, int studentId);

protected:
    // печатаем оценки и средние баллы одного студента
    void printBody(std::ostream& out) const override;

private:
    const Journal& journal_;
    int studentId_;
};
