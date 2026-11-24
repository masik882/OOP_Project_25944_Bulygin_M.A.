#include "Reports.h"

#include <iomanip>
#include <ostream>
#include <stdexcept>

void Report::print(std::ostream& out) const {
    out << "\nОтчёт об успеваемости\n";
    printBody(out);
}

StudentReport::StudentReport(const Journal& journal, int studentId)
    : journal_(journal), studentId_(studentId) {}

// показываем оценки и средний балл по каждой дисциплине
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
