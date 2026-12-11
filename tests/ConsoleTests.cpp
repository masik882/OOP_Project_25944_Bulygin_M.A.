#include <gtest/gtest.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool readFails = false;
UINT outputCodePage = 0;
std::vector<std::wstring> chunks;
std::size_t nextChunk = 0;

// возвращаем условный дескриптор для тестовой консоли
HANDLE testGetStdHandle(DWORD) {
    return nullptr;
}

// сообщаем программе что ввод идёт из консоли
BOOL testGetConsoleMode(HANDLE, LPDWORD) {
    return TRUE;
}

// запоминаем кодировку которую запросила программа
BOOL testSetConsoleOutputCP(UINT codePage) {
    outputCodePage = codePage;
    return TRUE;
}

// отдаём очередную часть тестового ввода или сообщаем о сбое
BOOL testReadConsoleW(HANDLE, LPVOID buffer, DWORD capacity, LPDWORD count, LPVOID) {
    if (readFails) {
        return FALSE;
    }
    if (nextChunk == chunks.size()) {
        *count = 0;
        return TRUE;
    }

    const std::wstring& chunk = chunks[nextChunk++];
    if (chunk.size() > capacity) {
        return FALSE;
    }
    std::copy(chunk.begin(), chunk.end(), static_cast<wchar_t*>(buffer));
    *count = static_cast<DWORD>(chunk.size());
    return TRUE;
}

}  // namespace

// подменяем консольный ввод и оставляем системное преобразование текста
#define GetStdHandle testGetStdHandle
#define GetConsoleMode testGetConsoleMode
#define SetConsoleOutputCP testSetConsoleOutputCP
#define ReadConsoleW testReadConsoleW
#include "../src/Console.cpp"
#undef ReadConsoleW
#undef SetConsoleOutputCP
#undef GetConsoleMode
#undef GetStdHandle

class WindowsConsoleTest : public testing::Test {
protected:
    // очищаем тестовый ввод и состояние консоли перед проверкой
    void SetUp() override {
        readFails = false;
        outputCodePage = 0;
        chunks.clear();
        nextChunk = 0;
        std::cin.clear();
    }

    // сбрасываем состояние входного потока после проверки
    void TearDown() override {
        std::cin.clear();
    }
};

// проверяем выбор кодировки для вывода русского текста
TEST_F(WindowsConsoleTest, ConfiguresUtf8Output) {
    initConsole();
    EXPECT_EQ(outputCodePage, CP_UTF8);
}

// проверяем чтение строки по частям и обработку пустой строки
TEST_F(WindowsConsoleTest, ConvertsMultipleChunksAndReadsAnEmptyLine) {
    chunks = {L"Привет", L", мир!\r\n", L"\r\n"};
    std::string line;

    ASSERT_TRUE(readLine(line));
    EXPECT_EQ(line, "Привет, мир!");
    ASSERT_TRUE(readLine(line));
    EXPECT_TRUE(line.empty());
}

// проверяем завершение чтения по управляющему символу
TEST_F(WindowsConsoleTest, StopsReadingOnCtrlZ) {
    chunks = {L"\x1a\r\n", L"Остаток\n"};
    std::string line;

    EXPECT_FALSE(readLine(line));
    EXPECT_TRUE(std::cin.eof());
    EXPECT_FALSE(readLine(line));
    EXPECT_EQ(nextChunk, 1u);
}

// проверяем конец ввода когда консоль не вернула символы
TEST_F(WindowsConsoleTest, SignalsEofWhenTheConsoleReturnsNoCharacters) {
    std::string line;

    EXPECT_FALSE(readLine(line));
    EXPECT_TRUE(std::cin.eof());
}

// проверяем завершение ввода при ошибке чтения
TEST_F(WindowsConsoleTest, SignalsEofWhenTheConsoleReadFails) {
    readFails = true;
    std::string line;

    EXPECT_FALSE(readLine(line));
    EXPECT_TRUE(std::cin.eof());
}
