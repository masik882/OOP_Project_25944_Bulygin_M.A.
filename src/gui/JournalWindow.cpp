#include "Journal.h"
#include "Reports.h"
#include "Storage.h"

#include <QApplication>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <exception>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

// собираем подпись записи из номера и имени
template <typename Entry>
QString entryLabel(const Entry& entry) {
    return QStringLiteral("%1. %2").arg(entry.getId()).arg(QString::fromStdString(entry.getName()));
}

// заполняем список и сохраняем выделение если запись осталась
template <typename Entry>
void fillList(QListWidget* list, const std::vector<Entry>& entries) {
    // запоминаем выбранную запись по её номеру
    const QListWidgetItem* previous = list->currentItem();
    const int selectedId = previous ? previous->data(Qt::UserRole).toInt() : 0;
    list->clear();
    QListWidgetItem* selected = nullptr;
    for (const Entry& entry : entries) {
        QListWidgetItem* item = new QListWidgetItem(entryLabel(entry), list);
        item->setData(Qt::UserRole, entry.getId());
        if (entry.getId() == selectedId) {
            selected = item;
        }
    }
    list->setCurrentItem(selected);
}

// обновляем варианты выбора и возвращаем прежний выбор
template <typename Entry>
void fillCombo(QComboBox* combo, const std::vector<Entry>& entries) {
    const int selectedId = combo->currentData().toInt();
    // временно отключаем сигналы пока список заполняется
    const QSignalBlocker blocker(combo);
    combo->clear();
    for (const Entry& entry : entries) {
        combo->addItem(entryLabel(entry), entry.getId());
    }
    if (combo->count() > 0) {
        const int index = combo->findData(selectedId);
        combo->setCurrentIndex(index >= 0 ? index : 0);
    }
}

class JournalWindow final : public QMainWindow {
public:
    // создаём главное окно с тремя вкладками и загружаем в них данные
    explicit JournalWindow(Journal journal) : journal_(std::move(journal)) {
        setWindowTitle(QStringLiteral("Электронный журнал успеваемости"));
        resize(820, 560);

        QWidget* content = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(content);
        layout->setContentsMargins(20, 16, 20, 16);
        layout->setSpacing(14);
        QLabel* title = new QLabel(QStringLiteral("Электронный журнал"));
        QFont titleFont = title->font();
        titleFont.setPointSize(titleFont.pointSize() + 6);
        titleFont.setBold(true);
        title->setFont(titleFont);
        layout->addWidget(title);

        QTabWidget* tabs = new QTabWidget;
        // создаём вкладку с оценками и две вкладки со списками
        tabs->addTab(makeGradesPage(), QStringLiteral("Оценки"));
        students_ = addListPage(tabs, QStringLiteral("Студенты"), QStringLiteral("Имя и фамилия"),
                                &Journal::addStudent, &Journal::removeStudent);
        subjects_ = addListPage(tabs, QStringLiteral("Дисциплины"), QStringLiteral("Название дисциплины"),
                                &Journal::addSubject, &Journal::removeSubject);
        layout->addWidget(tabs);
        setCentralWidget(content);
        refresh();
    }

private:
    using AddEntry = void (Journal::*)(const std::string&, int);
    using RemoveEntry = void (Journal::*)(int);

    // создаём общую форму добавления и удаления студентов или дисциплин
    QListWidget* addListPage(QTabWidget* tabs, const QString& title, const QString& fieldLabel,
                            AddEntry add, RemoveEntry remove) {
        QWidget* page = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(page);
        layout->setContentsMargins(14, 14, 14, 14);
        QLineEdit* name = new QLineEdit;
        QLabel* label = new QLabel(fieldLabel);
        label->setBuddy(name);
        QPushButton* addButton = new QPushButton(QStringLiteral("Добавить"));
        addButton->setEnabled(false);
        QHBoxLayout* entry = new QHBoxLayout;
        entry->addWidget(label);
        entry->addWidget(name, 1);
        entry->addWidget(addButton);
        layout->addLayout(entry);

        QListWidget* list = new QListWidget;
        list->setAccessibleName(title);
        layout->addWidget(list, 1);
        QPushButton* removeButton = new QPushButton(QStringLiteral("Удалить выбранное"));
        removeButton->setEnabled(false);
        layout->addWidget(removeButton, 0, Qt::AlignLeft);
        tabs->addTab(page, title);

        // разрешаем добавление только если в поле есть текст
        connect(name, &QLineEdit::textChanged, addButton, [addButton](const QString& text) {
            addButton->setEnabled(!text.trimmed().isEmpty());
        });
        // клавиша ввода выполняет то же действие что и кнопка добавления
        connect(name, &QLineEdit::returnPressed, addButton, &QPushButton::click);
        // добавляем запись и очищаем поле после сохранения
        connect(addButton, &QPushButton::clicked, this, [this, name, add] {
            const std::string value = name->text().trimmed().toStdString();
            if (applyChange([&](Journal& next) { (next.*add)(value, 0); })) {
                name->clear();
                name->setFocus();
            }
        });
        // включаем удаление когда в списке есть выделенная запись
        connect(list, &QListWidget::itemSelectionChanged, removeButton, [list, removeButton] {
            removeButton->setEnabled(!list->selectedItems().isEmpty());
        });
        // спрашиваем подтверждение перед удалением записи и её оценок
        connect(removeButton, &QPushButton::clicked, this, [this, list, remove] {
            const int id = list->currentItem()->data(Qt::UserRole).toInt();
            const QMessageBox::StandardButton answer = QMessageBox::question(
                this, QStringLiteral("Удаление записи"),
                QStringLiteral("Удалить выбранную запись и связанные с ней оценки?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer == QMessageBox::Yes) {
                applyChange([=](Journal& next) { (next.*remove)(id); });
            }
        });
        return list;
    }

    // создаём вкладку с оценками и отчётом и подключаем обработчики действий
    QWidget* makeGradesPage() {
        QWidget* page = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(page);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(10);
        QFormLayout* form = new QFormLayout;
        student_ = new QComboBox;
        subject_ = new QComboBox;
        student_->setPlaceholderText(QStringLiteral("Нет студентов"));
        subject_->setPlaceholderText(QStringLiteral("Нет дисциплин"));
        for (QComboBox* combo : {student_, subject_}) {
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            combo->setMinimumContentsLength(20);
        }
        QSpinBox* value = new QSpinBox;
        value->setRange(2, 5);
        value->setValue(5);
        addGrade_ = new QPushButton(QStringLiteral("Выставить оценку"));
        QHBoxLayout* gradeRow = new QHBoxLayout;
        gradeRow->addWidget(value);
        gradeRow->addWidget(addGrade_);
        gradeRow->addStretch();
        form->addRow(QStringLiteral("Студент"), student_);
        form->addRow(QStringLiteral("Дисциплина"), subject_);
        QLabel* valueLabel = new QLabel(QStringLiteral("Оценка"));
        valueLabel->setBuddy(value);
        form->addRow(valueLabel, gradeRow);
        layout->addLayout(form);

        QLabel* gradesLabel = new QLabel(QStringLiteral("Оценки по выбранной дисциплине"));
        grades_ = new QListWidget;
        grades_->setAccessibleName(gradesLabel->text());
        gradesLabel->setBuddy(grades_);
        layout->addWidget(gradesLabel);
        layout->addWidget(grades_, 1);

        QPushButton* edit = new QPushButton(QStringLiteral("Изменить оценку"));
        QPushButton* remove = new QPushButton(QStringLiteral("Удалить оценку"));
        edit->setEnabled(false);
        remove->setEnabled(false);
        QHBoxLayout* actions = new QHBoxLayout;
        actions->addWidget(edit);
        actions->addWidget(remove);
        actions->addStretch();
        layout->addLayout(actions);

        report_ = new QPlainTextEdit;
        report_->setReadOnly(true);
        report_->setAccessibleName(QStringLiteral("Отчёт об успеваемости"));
        layout->addWidget(report_, 1);

        // при смене студента обновляем его оценки и отчёт
        connect(student_, &QComboBox::currentIndexChanged, this, [this] {
            showGrades();
            showReport();
        });
        // при смене дисциплины обновляем список её оценок
        connect(subject_, &QComboBox::currentIndexChanged, this, [this] { showGrades(); });
        // выставляем оценку выбранному студенту по выбранной дисциплине
        connect(addGrade_, &QPushButton::clicked, this, [this, value] {
            applyChange([&](Journal& next) {
                next.addGrade(student_->currentData().toInt(), subject_->currentData().toInt(),
                              value->value());
            });
        });
        // включаем изменение и удаление когда выделена оценка
        connect(grades_, &QListWidget::itemSelectionChanged, this, [this, edit, remove] {
            const bool selected = !grades_->selectedItems().isEmpty();
            edit->setEnabled(selected);
            remove->setEnabled(selected);
        });
        // показываем текущее значение и сохраняем новое после подтверждения
        connect(edit, &QPushButton::clicked, this, [this] {
            const int row = grades_->row(grades_->selectedItems().front());
            const std::size_t index = selectedGradeIndex();
            bool accepted = false;
            const int newValue = QInputDialog::getInt(
                this, QStringLiteral("Изменение оценки"), QStringLiteral("Новая оценка"),
                journal_.getGrades()[index].getValue(), 2, 5, 1, &accepted);
            if (accepted && applyChange([=](Journal& next) { next.updateGrade(index, newValue); })) {
                // после обновления снова выделяем изменённую оценку
                grades_->setCurrentRow(row);
            }
        });
        // удаляем выделенную оценку после подтверждения
        connect(remove, &QPushButton::clicked, this, [this] {
            const std::size_t index = selectedGradeIndex();
            const QMessageBox::StandardButton answer = QMessageBox::question(
                this, QStringLiteral("Удаление оценки"), QStringLiteral("Удалить выбранную оценку?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer == QMessageBox::Yes) {
                applyChange([index](Journal& next) { next.removeGrade(index); });
            }
        });
        return page;
    }

    // получаем позицию выбранной оценки в общем списке журнала
    std::size_t selectedGradeIndex() const {
        return static_cast<std::size_t>(grades_->selectedItems().front()->data(Qt::UserRole).toULongLong());
    }

    // сохраняем изменения и обновляем окно при успешной записи
    template <typename Change>
    bool applyChange(Change change) {
        // сначала сохраняем копию чтобы при ошибке оставить прежние данные
        try {
            Journal next = journal_;
            change(next);
            saveJournal(next);
            journal_ = std::move(next);
        } catch (const std::exception& error) {
            QMessageBox::warning(this, QStringLiteral("Ошибка журнала"), QString::fromUtf8(error.what()));
            return false;
        }
        refresh();
        statusBar()->showMessage(QStringLiteral("Изменения сохранены"), 3000);
        return true;
    }

    // обновляем списки и отчёт после изменения журнала
    void refresh() {
        fillList(students_, journal_.getStudents());
        fillList(subjects_, journal_.getSubjects());
        fillCombo(student_, journal_.getStudents());
        fillCombo(subject_, journal_.getSubjects());
        addGrade_->setEnabled(student_->count() > 0 && subject_->count() > 0);
        showGrades();
        showReport();
    }

    // показываем оценки выбранного студента по выбранной дисциплине
    void showGrades() {
        grades_->clear();
        const int studentId = student_->currentData().toInt();
        const int subjectId = subject_->currentData().toInt();
        const std::vector<Grade>& grades = journal_.getGrades();
        for (std::size_t index = 0; index < grades.size(); ++index) {
            const Grade& grade = grades[index];
            if (grade.getStudentId() == studentId && grade.getSubjectId() == subjectId) {
                QListWidgetItem* item = new QListWidgetItem(
                    QStringLiteral("%1. %2").arg(grades_->count() + 1).arg(grade.getValue()), grades_);
                // храним позицию в журнале чтобы различать одинаковые оценки
                item->setData(Qt::UserRole, static_cast<qulonglong>(index));
            }
        }
    }

    // показываем отчёт по всем оценкам выбранного студента
    void showReport() {
        if (student_->currentIndex() < 0) {
            report_->setPlainText(QStringLiteral("Добавьте студента на вкладке «Студенты»."));
            return;
        }
        // используем тот же отчёт что и в консоли
        std::ostringstream text;
        StudentReport(journal_, student_->currentData().toInt()).print(text);
        report_->setPlainText(QString::fromStdString(text.str()).trimmed());
    }

    Journal journal_;
    QListWidget* students_ = nullptr;
    QListWidget* subjects_ = nullptr;
    QComboBox* student_ = nullptr;
    QComboBox* subject_ = nullptr;
    QPushButton* addGrade_ = nullptr;
    QListWidget* grades_ = nullptr;
    QPlainTextEdit* report_ = nullptr;
};

}  // namespace

// загружаем журнал и запускаем графическое приложение
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    try {
        JournalWindow window(loadJournal());
        window.show();
        // запускаем обработку действий пользователя в окне
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка открытия журнала"),
                              QString::fromUtf8(error.what()));
        return 1;
    }
}
