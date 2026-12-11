#include "Reports.h"

#include <iomanip>
#include <ostream>
#include <stdexcept>

// печатаем общий заголовок и вызываем печать содержимого
void Report::print(std::ostream& out) const {
    out << "\nОтчёт об успеваемости\n";
    printBody(out);
}

// запоминаем журнал и номер студента для отчёта
StudentReport::StudentReport(const Journal& journal, int studentId)
    : journal_(journal), studentId_(studentId) {}

// печатаем оценки и считаем средние баллы студента
void StudentReport::printBody(std::ostream& out) const {
    int index = journal_.findStudent(studentId_);
    if (index == -1) {
        throw std::invalid_argument("Студент не найден.");
    }

    out << journal_.getStudents()[index].getName() << '\n';
    out << std::fixed << std::setprecision(2);
    double total = 0;
    int subjectCount = 0;
    for (const Subject& subject : journal_.getSubjects()) {
        double sum = 0;
        int count = 0;
        for (const Grade& grade : journal_.getGrades()) {
            if (grade.getStudentId() == studentId_ && grade.getSubjectId() == subject.getId()) {
                if (count == 0) {
                    out << subject.getName() << ':';
                }
                out << ' ' << grade.getValue();
                sum += grade.getValue();
                ++count;
            }
        }
        if (count > 0) {
            double average = sum / count;
            out << " (средний балл: " << average << ")\n";
            // каждая дисциплина с оценками даёт один средний балл для итога
            total += average;
            ++subjectCount;
        }
    }
    if (subjectCount == 0) {
        out << "Оценок пока нет.\n";
    } else {
        out << "Итоговый балл: " << total / subjectCount << '\n';
    }
}
