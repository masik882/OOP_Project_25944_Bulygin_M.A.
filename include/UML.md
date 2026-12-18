# UML-диаграмма классов электронного журнала

```mermaid
classDiagram
    direction TB

    class Student {
        -int id_
        -string name_
        +Student(id, name)
        +getId() int
        +getName() string
    }

    class Subject {
        -int id_
        -string name_
        +Subject(id, name)
        +getId() int
        +getName() string
    }

    class Grade {
        -int studentId_
        -int subjectId_
        -int value_
        +Grade(studentId, subjectId, value)
        +getStudentId() int
        +getSubjectId() int
        +getValue() int
    }

    class Journal {
        -vector~Student~ students_
        -vector~Subject~ subjects_
        -vector~Grade~ grades_
        +addStudent(name, id)
        +addSubject(name, id)
        +addGrade(studentId, subjectId, value)
        +updateGrade(index, value)
        +removeGrade(index)
        +removeStudent(id)
        +removeSubject(id)
        +findStudent(id) int
        +findSubject(id) int
        +getStudents() vector~Student~
        +getSubjects() vector~Subject~
        +getGrades() vector~Grade~
        -removeUnusedGrades()
    }

    class Report {
        <<abstract>>
        +print(out)
        #printBody(out)*
    }

    class StudentReport {
        -Journal journal_
        -int studentId_
        +StudentReport(journal, studentId)
        #printBody(out)
    }

    class QMainWindow {
        <<Qt>>
    }

    class JournalWindow {
        -Journal journal_
        +JournalWindow(journal)
        -addListPage(tabs, title, fieldLabel, add, remove) QListWidget
        -makeGradesPage() QWidget
        -selectedGradeIndex() size_t
        -applyChange(change) bool
        -refresh()
        -showGrades()
        -showReport()
    }

    Journal "1" *-- "0..*" Student : хранит
    Journal "1" *-- "0..*" Subject : хранит
    Journal "1" *-- "0..*" Grade : хранит
    Grade "0..*" --> "1" Student : по studentId_
    Grade "0..*" --> "1" Subject : по subjectId_
    Report <|-- StudentReport
    StudentReport --> "1" Journal : ссылка для чтения
    QMainWindow <|-- JournalWindow
    JournalWindow "1" *-- "1" Journal : владеет
    JournalWindow ..> StudentReport : строит отчёт
```

- `Journal` хранит записи в векторах. При удалении студента или дисциплины журнал удаляет связанные оценки.
- `Grade` хранит номера студента и дисциплины. Изменение и удаление конкретной оценки выполняются по её позиции в списке журнала.
- `Report` печатает заголовок и передаёт формирование содержимого классу `StudentReport`. Окно Qt использует этот же класс для отображения отчёта.
- Типы на схеме сокращены для читаемости. Знаки `+`, `-` и `#` обозначают открытый, закрытый и защищённый доступ.

Исходники [Journal.h](Journal.h), [Reports.h](Reports.h), [JournalWindow.cpp](../src/gui/JournalWindow.cpp).
