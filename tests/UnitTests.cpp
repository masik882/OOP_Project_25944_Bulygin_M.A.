#include "Journal.h"
#include "Reports.h"
#include "Storage.h"

#include <gtest/gtest.h>

#include <climits>
#include <sstream>
#include <stdexcept>

// проверяем назначение номеров и добавление студентов с одинаковыми именами
TEST(JournalTest, AssignsIdsAndAllowsIdenticalNames) {
    Journal journal;
    journal.addStudent("Анна Иванова", 8);
    journal.addStudent("Анна Иванова", 3);
    journal.addStudent("Иван Петров");
    journal.addSubject("Математика", 4);
    journal.addSubject("История", 2);
    journal.addSubject("Физика");

    ASSERT_EQ(journal.getStudents().size(), 3u);
    ASSERT_EQ(journal.getSubjects().size(), 3u);
    EXPECT_EQ(journal.getStudents()[2].getId(), 1);
    EXPECT_EQ(journal.getSubjects()[2].getId(), 1);
    EXPECT_EQ(journal.findStudent(8), 0);
    EXPECT_EQ(journal.findStudent(3), 1);
    EXPECT_EQ(journal.findSubject(2), 1);
}

// проверяем что ошибочные операции не меняют журнал
TEST(JournalTest, RejectsInvalidOperationsWithoutChangingData) {
    Journal journal;
    journal.addStudent("Анна Иванова", 8);
    journal.addSubject("Математика", 4);

    EXPECT_THROW(journal.addStudent(" "), std::invalid_argument);
    EXPECT_THROW(journal.addSubject("\t"), std::invalid_argument);
    EXPECT_THROW(journal.addStudent("Пётр", -1), std::invalid_argument);
    EXPECT_THROW(journal.addSubject("Русский язык", -1), std::invalid_argument);
    EXPECT_THROW(journal.addStudent("Пётр", 8), std::invalid_argument);
    EXPECT_THROW(journal.addSubject("Русский язык", 4), std::invalid_argument);
    EXPECT_THROW(journal.addGrade(8, 4, 1), std::invalid_argument);
    EXPECT_THROW(journal.addGrade(8, 4, 6), std::invalid_argument);
    EXPECT_THROW(journal.addGrade(99, 4, 5), std::invalid_argument);
    EXPECT_THROW(journal.addGrade(8, 99, 5), std::invalid_argument);
    EXPECT_THROW(journal.updateGrade(0, 5), std::invalid_argument);
    EXPECT_THROW(journal.removeGrade(0), std::invalid_argument);
    EXPECT_THROW(journal.removeStudent(99), std::invalid_argument);
    EXPECT_THROW(journal.removeSubject(99), std::invalid_argument);
    EXPECT_EQ(journal.getStudents().size(), 1u);
    EXPECT_EQ(journal.getSubjects().size(), 1u);
    EXPECT_TRUE(journal.getGrades().empty());
}

// проверяем назначение номера после записи с максимально допустимым номером
TEST(JournalTest, HandlesMaximumIdWhenAddingNewEntries) {
    Journal journal;
    journal.addStudent("Последний студент", INT_MAX);
    journal.addSubject("Последняя дисциплина", INT_MAX);

    journal.addStudent("Пётр");
    EXPECT_EQ(journal.findStudent(1), 1);
    journal.addSubject("Русский язык");
    EXPECT_EQ(journal.findSubject(1), 1);
}

// проверяем повторное использование номера без переноса оценок удалённого студента
TEST(JournalTest, ReusesSmallestFreeStudentIdAfterDeletion) {
    Journal journal;
    journal.addStudent("Анна");
    journal.addStudent("Иван");
    journal.addStudent("Пётр");
    journal.addSubject("Математика");
    journal.addGrade(2, 1, 3);
    journal.addGrade(3, 1, 5);

    journal.removeStudent(2);
    journal.addStudent("Мария");

    ASSERT_EQ(journal.getStudents().size(), 3u);
    EXPECT_EQ(journal.getStudents().back().getId(), 2);
    EXPECT_EQ(journal.findStudent(3), 1);
    ASSERT_EQ(journal.getGrades().size(), 1u);
    EXPECT_EQ(journal.getGrades().front().getStudentId(), 3);
    EXPECT_EQ(journal.getGrades().front().getValue(), 5);
}

// проверяем повторное использование номера без переноса оценок удалённой дисциплины
TEST(JournalTest, ReusesSmallestFreeSubjectIdAfterDeletion) {
    Journal journal;
    journal.addStudent("Анна");
    journal.addSubject("Математика");
    journal.addSubject("История");
    journal.addSubject("Физика");
    journal.addGrade(1, 2, 3);
    journal.addGrade(1, 3, 5);

    journal.removeSubject(2);
    journal.addSubject("Литература");

    ASSERT_EQ(journal.getSubjects().size(), 3u);
    EXPECT_EQ(journal.getSubjects().back().getId(), 2);
    EXPECT_EQ(journal.findSubject(3), 1);
    ASSERT_EQ(journal.getGrades().size(), 1u);
    EXPECT_EQ(journal.getGrades().front().getSubjectId(), 3);
    EXPECT_EQ(journal.getGrades().front().getValue(), 5);
}

// проверяем что при удалении остаются оценки других записей
TEST(JournalTest, RemovesOnlyGradesLinkedToDeletedEntries) {
    Journal journal;
    journal.addStudent("Анна Иванова", 8);
    journal.addStudent("Иван Петров", 3);
    journal.addSubject("Математика", 4);
    journal.addSubject("История", 2);
    journal.addGrade(8, 4, 5);
    journal.addGrade(3, 4, 4);
    journal.addGrade(3, 2, 2);

    journal.removeStudent(8);
    EXPECT_EQ(journal.findStudent(8), -1);
    EXPECT_EQ(journal.getGrades().size(), 2u);

    journal.removeSubject(4);
    EXPECT_EQ(journal.findSubject(4), -1);
    ASSERT_EQ(journal.getGrades().size(), 1u);
    const Grade& grade = journal.getGrades().front();
    EXPECT_EQ(grade.getStudentId(), 3);
    EXPECT_EQ(grade.getSubjectId(), 2);
    EXPECT_EQ(grade.getValue(), 2);
}

// сверяем заголовок отчёта и расчёт средних баллов
TEST(ReportTest, TemplateMethodPrintsHeaderAndStudentAverages) {
    Journal journal;
    journal.addStudent("Анна Иванова", 1);
    journal.addStudent("Иван Петров", 2);
    journal.addSubject("Математика", 1);
    journal.addSubject("История", 2);
    journal.addSubject("Физика", 3);
    journal.addGrade(1, 1, 5);
    journal.addGrade(1, 1, 4);
    journal.addGrade(1, 2, 2);
    journal.addGrade(2, 1, 3);

    StudentReport studentReport(journal, 1);
    const Report& report = studentReport;
    std::ostringstream output;
    report.print(output);

    EXPECT_EQ(output.str(),
              "\nОтчёт об успеваемости\nАнна Иванова\n"
              "Математика: 5 4 (средний балл: 4.50)\n"
              "История: 2 (средний балл: 2.00)\n"
              "Итоговый балл: 3.25\n");
}

// проверяем сообщение для студента без оценок
TEST(ReportTest, PrintsMessageWhenThereAreNoGrades) {
    Journal journal;
    journal.addStudent("Пётр Сидоров", 3);
    journal.addSubject("Математика", 1);
    std::ostringstream output;

    StudentReport(journal, 3).print(output);

    EXPECT_EQ(output.str(), "\nОтчёт об успеваемости\nПётр Сидоров\nОценок пока нет.\n");
}

// проверяем ошибку при отчёте по неизвестному студенту
TEST(ReportTest, RejectsUnknownStudent) {
    Journal journal;
    std::ostringstream output;

    EXPECT_THROW(StudentReport(journal, 99).print(output), std::invalid_argument);
}

// поток с правильным заголовком сообщает об ошибке на следующей строке
class FailingBuffer : public std::stringbuf {
public:
    // передаём в тестовый поток правильный заголовок
    FailingBuffer() : std::stringbuf("#GRADEBOOK;2\r\n") {}

protected:
    // имитируем ошибку после чтения заголовка
    int_type underflow() override {
        throw std::runtime_error("Simulated read failure");
    }
};

// проверяем сообщение об ошибке чтения после правильного заголовка
TEST(StorageTest, ReportsReadFailureAfterValidHeader) {
    FailingBuffer buffer;
    std::istream file(&buffer);

    try {
        readJournal(file, "broken.txt");
        FAIL() << "Expected a file read error";
    } catch (const std::runtime_error& error) {
        EXPECT_STREQ(error.what(), "Ошибка чтения журнала broken.txt.");
    }
}
