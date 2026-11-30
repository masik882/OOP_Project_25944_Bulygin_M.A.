#pragma once

#include "Journal.h"

#include <iosfwd>

// шаблонный метод: print() задаёт порядок вывода, наследник печатает содержимое
class Report {
public:
    virtual ~Report() = default;
    void print(std::ostream& out) const;

protected:
    virtual void printBody(std::ostream& out) const = 0;
};

// отчёт с оценками и средним баллом одного студента
class StudentReport : public Report {
public:
    StudentReport(const Journal& journal, int studentId);

protected:
    void printBody(std::ostream& out) const override;

private:
    const Journal& journal_;
    int studentId_;
};
