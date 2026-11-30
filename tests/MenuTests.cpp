#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// используем точку входа программы с другим именем, чтобы main предоставлял GoogleTest
#define main gradebookMain
#include "../src/main.cpp"
#undef main

namespace {

namespace fs = std::filesystem;

struct MenuResult {
    int code;
    std::string output;
    std::string error;
};

class RedirectConsole {
public:
    RedirectConsole(std::istream& input, std::ostream& output, std::ostream& error)
        : input_(std::cin.rdbuf(input.rdbuf())), output_(std::cout.rdbuf(output.rdbuf())),
          error_(std::cerr.rdbuf(error.rdbuf())), flags_(std::cout.flags()),
          precision_(std::cout.precision()) {
#ifdef _WIN32
        // выбираем в Console.cpp тот же путь, что и при вводе из файла
        SetStdHandle(STD_INPUT_HANDLE, nullptr);
#endif
    }

    ~RedirectConsole() {
        std::cin.rdbuf(input_);
        std::cout.rdbuf(output_);
        std::cerr.rdbuf(error_);
        std::cout.flags(flags_);
        std::cout.precision(precision_);
#ifdef _WIN32
        SetStdHandle(STD_INPUT_HANDLE, handle_);
        if (codePage_ != 0) {
            SetConsoleOutputCP(codePage_);
        }
#endif
    }

private:
    std::streambuf* input_;
    std::streambuf* output_;
    std::streambuf* error_;
    std::ios::fmtflags flags_;
    std::streamsize precision_;
#ifdef _WIN32
    HANDLE handle_ = GetStdHandle(STD_INPUT_HANDLE);
    UINT codePage_ = GetConsoleOutputCP();
#endif
};

MenuResult runApp(std::istream& input) {
    std::ostringstream output;
    std::ostringstream error;
    RedirectConsole redirect(input, output, error);
    int code = gradebookMain();
    return {code, output.str(), error.str()};
}

MenuResult runApp(const std::string& commands) {
    std::istringstream input(commands);
    return runApp(input);
}

TEST(MenuInputTest, ReadsFromAStreamAndKeepsEofAfterTheInputEnds) {
    std::istringstream input("Физика\n");
    std::ostringstream output;
    std::ostringstream error;
    RedirectConsole redirect(input, output, error);
    std::string line;

    EXPECT_TRUE(readLine(line));
    EXPECT_EQ(line, "Физика");
    EXPECT_FALSE(readLine(line));
    EXPECT_FALSE(readLine(line));
}

void writeFile(const fs::path& path, const std::string& contents) {
    std::ofstream file(path, std::ios::binary);
    file << contents;
    file.close();
    if (!file) {
        throw std::runtime_error("Could not write test file");
    }
}

std::string readFile(const fs::path& path, std::ios::openmode mode = std::ios::in) {
    std::ifstream file(path, mode);
    if (!file) {
        throw std::runtime_error("Could not read test file");
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

class MenuTest : public testing::Test {
protected:
    const fs::path data_ = "journal-simple.txt";

    void SetUp() override {
        previous_ = fs::current_path();
        const fs::path temp = fs::temp_directory_path();
        auto time = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int suffix = 0; suffix < 20; ++suffix) {
            fs::path candidate = temp / ("gradebook-test-" + std::to_string(time) +
                                         "-" + std::to_string(suffix));
            if (fs::create_directory(candidate)) {
                folder_ = candidate;
                fs::current_path(folder_);
                return;
            }
        }
        FAIL() << "Could not create a unique temporary test directory";
    }

    void TearDown() override {
        if (!folder_.empty()) {
            fs::current_path(previous_);
            fs::remove_all(folder_);
        }
    }

private:
    fs::path previous_;
    fs::path folder_;
};

TEST_F(MenuTest, AddsListsAndReloadsDataThenRemovesLinkedGrades) {
    MenuResult result = runApp(
        "1\n4\n3\n6\n7\n8\n"
        "2\n  Анна Иванова  \n2\nИван Петров\n7\n1\n"
        "5\nМатематика; курс\\практика\n5\nИстория\n1\n4\n8\n1\n"
        "7\n1\n1\n5\n7\n1\n1\n4\n7\n1\n2\n2\n7\n2\n1\n3\n8\n1\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    for (const char* text : {"Список студентов пуст.", "Список дисциплин пуст.",
                             "1. Анна Иванова", "2. История", "Оценок пока нет.",
                             "Математика; курс\\практика: 5 4 (средний балл: 4.50)",
                             "Итоговый балл: 3.25"}) {
        EXPECT_NE(result.output.find(text), std::string::npos) << text;
    }
    EXPECT_EQ(readFile(data_),
              "#GRADEBOOK;2\nSTUDENT;1;Анна Иванова\nSTUDENT;2;Иван Петров\n"
              "SUBJECT;1;Математика\\; курс\\\\практика\nSUBJECT;2;История\n"
              "GRADE;1;1;5\nGRADE;1;1;4\nGRADE;1;2;2\nGRADE;2;1;3\n");

    result = runApp("8\n1\n6\n1\n8\n2\n3\n1\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    EXPECT_NE(result.output.find("Итоговый балл: 3.25"), std::string::npos);
    EXPECT_NE(result.output.find("Оценок пока нет."), std::string::npos);
    EXPECT_EQ(readFile(data_), "#GRADEBOOK;2\nSTUDENT;2;Иван Петров\nSUBJECT;2;История\n");
}

TEST_F(MenuTest, ReturnsToTheMenuAfterInputErrors) {
    MenuResult result = runApp(
        "текст\n1x\n99\n2\n   \n5\n \t \n2\nАнна Иванова\n5\nИстория\n"
        "7\n42\n7\n1\n42\n7\n1\n1\n6\n7\n1\n1\n5\n8\n1\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    for (const char* reason : {"Введите целое число.", "Такого пункта нет.",
                               "Поле не может быть пустым.", "Студент не найден.",
                               "Дисциплина не найдена.", "Оценка должна быть от 2 до 5."}) {
        EXPECT_NE(result.output.find(std::string("Ошибка: ") + reason), std::string::npos) << reason;
    }
    EXPECT_NE(result.output.find("Итоговый балл: 5.00"), std::string::npos);
    EXPECT_EQ(readFile(data_), "#GRADEBOOK;2\nSTUDENT;1;Анна Иванова\nSUBJECT;1;История\nGRADE;1;1;5\n");
}

TEST_F(MenuTest, StopsAtEofWithoutSavingAnIncompleteAction) {
    for (const char* commands : {"", "2\n", "5\n"}) {
        SCOPED_TRACE(commands);
        EXPECT_EQ(runApp(commands).code, 0);
        EXPECT_FALSE(fs::exists(data_));
    }

    ASSERT_EQ(runApp("2\nАнна Иванова\n5\nИстория\n0\n").code, 0);
    std::string saved = readFile(data_, std::ios::binary);
    for (const char* commands : {"3\n", "6\n", "7\n", "7\n1\n", "7\n1\n1\n", "8\n"}) {
        SCOPED_TRACE(commands);
        EXPECT_EQ(runApp(commands).code, 0);
        EXPECT_EQ(readFile(data_, std::ios::binary), saved);
    }
}

TEST_F(MenuTest, ImportsLegacyDataWithoutChangingItsFile) {
    const fs::path legacy = "journal.txt";
    const std::string original =
        "#GRADEBOOK;1\r\n\r\nGROUP;3;Группа\r\nSUBJECT;4;Физика\r\n"
        "TEACHER;2;Иван;Иванов;4\r\nSTUDENT;8;Пётр;Петров;3\r\n"
        "GRADE;8;4;2;5;3;13.10.2026;Комментарий\r\n";
    writeFile(legacy, original);

    MenuResult result = runApp("8\n8\n2\nНовый студент\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    EXPECT_NE(result.output.find("Физика: 5 (средний балл: 5.00)"), std::string::npos);
    EXPECT_NE(readFile(data_).find("STUDENT;9;Новый студент"), std::string::npos);
    EXPECT_EQ(readFile(legacy, std::ios::binary), original);
    result = runApp("8\n8\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    EXPECT_NE(result.output.find("Итоговый балл: 5.00"), std::string::npos);
}

TEST_F(MenuTest, PreservesEscapedNewlinesWhenSaving) {
    writeFile(data_, "#GRADEBOOK;2\nSTUDENT;1;First\\nLast\n");
    MenuResult result = runApp("1\n5\nИстория\n0\n");
    ASSERT_EQ(result.code, 0) << result.error;
    EXPECT_NE(result.output.find("First\nLast"), std::string::npos);
    EXPECT_NE(readFile(data_).find("STUDENT;1;First\\nLast"), std::string::npos);
}

TEST_F(MenuTest, ReportsMalformedFilesWithoutChangingThem) {
    const struct {
        const char* contents;
        const char* reason;
    } cases[] = {
        {"", "Не удалось прочитать"},
        {"#OTHER\n", "Не удалось прочитать"},
        {"#GRADEBOOK;2\nSTUDENT;x;Анна\n", "строка 2"},
        {"#GRADEBOOK;2\nSTUDENT;0;Анна\n", "строка 2"},
        {"#GRADEBOOK;2\nSUBJECT;2X;Физика\n", "строка 2"},
        {"#GRADEBOOK;2\nSTUDENT;1;Анна\nSTUDENT;1;Иван\n", "строка 3"},
        {"#GRADEBOOK;2\nGRADE;9;2;5\n", "строка 2"},
        {"#GRADEBOOK;2\nSUBJECT;1\n", "строка 2"},
        {"#GRADEBOOK;2\nUNKNOWN;1;Имя\n", "строка 2"},
    };

    for (const auto& test : cases) {
        SCOPED_TRACE(test.contents);
        writeFile(data_, test.contents);
        MenuResult result = runApp("0\n");
        EXPECT_EQ(result.code, 1);
        EXPECT_NE(result.error.find(test.reason), std::string::npos);
        EXPECT_NE(result.error.find(data_.string()), std::string::npos);
        EXPECT_EQ(readFile(data_, std::ios::binary), test.contents);
    }
}

// блокируем путь к файлу при первом чтении команды, после загрузки журнала
class SaveBlockedInput : public std::stringbuf {
public:
    explicit SaveBlockedInput(const fs::path& destination) : destination_(destination) {}

protected:
    int_type underflow() override {
        if (started_) {
            return traits_type::eof();
        }
        started_ = true;
        fs::create_directory(destination_);
        writeFile(destination_ / "existing.txt", "original");
        str("2\nАнна Иванова\n");
        return std::stringbuf::underflow();
    }

private:
    fs::path destination_;
    bool started_ = false;
};

TEST_F(MenuTest, KeepsDestinationAndCleansUpWhenSaveFails) {
    SaveBlockedInput buffer(data_);
    std::istream input(&buffer);
    MenuResult result = runApp(input);

    EXPECT_EQ(result.code, 1);
    EXPECT_NE(result.error.find("Не удалось сохранить журнал"), std::string::npos);
    EXPECT_EQ(readFile(data_ / "existing.txt"), "original");
    for (const auto& entry : fs::directory_iterator(fs::current_path())) {
        EXPECT_NE(entry.path().extension(), ".tmp");
    }
}

}  // namespace
