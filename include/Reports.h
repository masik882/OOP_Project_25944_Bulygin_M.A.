#pragma once

#include "Journal.h"

#include <iosfwd>

// базовый класс задаёт общий порядок печати отчёта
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
