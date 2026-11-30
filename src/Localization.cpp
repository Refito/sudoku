#include "Localization.h"

#include <stdexcept>

namespace
{
    struct Translation
    {
        const char *english;
        const char *bulgarian;
    };

    const Translation Translations[]{
        {"SUDOKU", u8"СУДОКУ"},
        {"A little focus. One number at a time.", u8"Малко концентрация. Число по число."},
        {"Choose your difficulty", u8"Избери трудност"},
        {"Each puzzle has exactly one solution.", u8"Всеки пъзел има точно едно решение."},
        {"Easy", u8"Лесно"},
        {"Medium", u8"Средно"},
        {"Hard", u8"Трудно"},
        {"Expert", u8"Експерт"},
        {"New game", u8"Нова игра"},
        {"Resume game", u8"Продължи играта"},
        {"Check", u8"Провери"},
        {"Erase", u8"Изтрий"},
        {"Hint", u8"Подсказка"},
        {"Submit", u8"Предай"},
        {"EN", u8"БГ"},
        {"Level", u8"Ниво"},
        {"Time", u8"Време"},
        {"COMPLETED", u8"ЗАВЪРШЕНО"},
        {"YOUR NEXT MOVE", u8"ТВОЯТ СЛЕДВАЩ ХОД"},
        {"Use the mouse or keys 1-9", u8"Използвай мишката или клавишите 1-9"},
        {"Arrows: move   |   Delete: erase   |   Enter: submit   |   Esc: menu",
         u8"Стрелки: избор   |   Delete: изтрий   |   Enter: предай   |   Esc: меню"},
        {"Creating your puzzle...", u8"Създаване на пъзел..."},
        {"Could not create a puzzle. Try again.", u8"Пъзелът не беше създаден. Опитай отново."},
        {"Choose a difficulty to start.", u8"Избери трудност, за да започнеш."},
        {"Choose a level for a new puzzle, or resume your game.", u8"Избери ниво за нов пъзел или продължи играта."},
        {"Select a cell, then choose a number.", u8"Избери клетка, след това избери число."},
        {"Puzzle completed. Well done!", u8"Пъзелът е решен. Браво!"},
        {"Done.", u8"Готово."},
        {"Select a cell first.", u8"Първо избери клетка."},
        {"This starting number cannot be changed.", u8"Това начално число не може да се променя."},
        {"Enter a number before checking.", u8"Въведи число преди проверката."},
        {"No attempts remaining.", u8"Няма останали опити."},
        {"The number is correct.", u8"Числото е правилно."},
        {"There is an incorrect number.", u8"Има неправилно число."},
        {"Fill every cell before submitting.", u8"Попълни всички клетки, преди да предадеш."},
        {"You won! Your time: ", u8"Победа! Твоето време: "},
        {"Puzzle completed. Start a new game.", u8"Пъзелът е решен. Започни нова игра."},
        {"Enter a number from 1 to 9.", u8"Въведи число от 1 до 9."},
        {"Best times", u8"Топ времена"},
        {"Best", u8"Рекорд"},
        {"No record yet", u8"Още няма рекорд"},
        {"New best time!", u8"Нов рекорд!"},
        {"Saved times could not be loaded.", u8"Записаните времена не бяха заредени."},
        {"Best time could not be saved.", u8"Рекордът не беше записан във файла."},
        {"Undo", u8"Назад"},
        {"Redo", u8"Повтори"},
        {"Pencil marks", u8"Бележки"},
        {"Replay", u8"Преглед"},
        {"Exit replay", u8"Край преглед"},
        {"Previous", u8"Предишен"},
        {"Next", u8"Следващ"},
        {"Cancel", u8"Откажи"},
        {"No supported logical move. Try another technique.", u8"Няма ход с поддържаните техники. Опитай друга техника."},
        {"Exit replay to continue playing.", u8"Излез от прегледа, за да продължиш."},
        {"No move in this direction.", u8"Няма ход в тази посока."},
        {"N: notes | Z/Y: undo/redo | R: replay | H: hint", u8"N: бележки | Z/Y: назад/повтори | R: преглед | H: подсказка"},
        {"Logical steps", u8"Логически стъпки"},
        {"Solver trace", u8"Логически преглед"}};

    static_assert(sizeof(Translations) / sizeof(Translations[0]) == static_cast<int>(TextKey::Count),
                  "Every text key needs an English and Bulgarian translation.");
}

Localization::Localization(Language language) : language_(language)
{
    if (language != Language::English && language != Language::Bulgarian)
        throw std::invalid_argument("Unknown language.");
}

Language Localization::getLanguage() const { return language_; }

void Localization::toggleLanguage()
{
    language_ = language_ == Language::English ? Language::Bulgarian : Language::English;
}

std::string Localization::get(TextKey key) const
{
    int index = static_cast<int>(key);
    if (index < 0 || index >= static_cast<int>(TextKey::Count))
        throw std::out_of_range("Unknown text key.");
    return language_ == Language::English ? Translations[index].english : Translations[index].bulgarian;
}

TextKey Localization::difficultyKey(Difficulty difficulty)
{
    switch (difficulty)
    {
    case Difficulty::Easy:
        return TextKey::Easy;
    case Difficulty::Medium:
        return TextKey::Medium;
    case Difficulty::Hard:
        return TextKey::Hard;
    case Difficulty::Expert:
        return TextKey::Expert;
    }
    throw std::invalid_argument("Unknown difficulty.");
}

TextKey Localization::resultKey(GameResult result)
{
    switch (result)
    {
    case GameResult::Success:
        return TextKey::Done;
    case GameResult::NoSelection:
        return TextKey::NoSelection;
    case GameResult::FixedCell:
        return TextKey::FixedCell;
    case GameResult::EmptyCell:
        return TextKey::EmptyCell;
    case GameResult::NoAttempts:
        return TextKey::NoAttempts;
    case GameResult::Correct:
        return TextKey::Correct;
    case GameResult::Incorrect:
        return TextKey::Incorrect;
    case GameResult::Incomplete:
        return TextKey::Incomplete;
    case GameResult::Won:
        return TextKey::Won;
    case GameResult::Finished:
        return TextKey::Finished;
    case GameResult::NoLogicalMove:
        return TextKey::NoLogicalMove;
    case GameResult::Replaying:
        return TextKey::Replaying;
    case GameResult::NoHistory:
        return TextKey::NoHistory;
    case GameResult::InvalidValue:
        return TextKey::InvalidValue;
    }
    throw std::invalid_argument("Unknown game result.");
}

std::string Localization::explain(const LogicalStep &step) const
{
    bool bg = language_ == Language::Bulgarian;
    auto coordinate = [bg](int cell)
    {
        return std::string(bg ? u8"р" : "r") + std::to_string(cell / 9 + 1) +
               (bg ? u8"к" : "c") + std::to_string(cell % 9 + 1);
    };
    if (step.technique == Technique::NakedSingle)
        return coordinate(step.cell) + (bg ? u8": единствен кандидат е " : ": the only candidate is ") +
               std::to_string(step.value) + ".";
    if (step.technique == Technique::HiddenSingle)
    {
        if (step.cells.empty())
            throw std::invalid_argument("A hidden single needs a supporting unit.");
        bool row = step.cells.front() / 9 == step.cells.back() / 9;
        bool col = step.cells.front() % 9 == step.cells.back() % 9;
        std::string unit = bg ? (row ? u8"реда" : col ? u8"колоната"
                                                      : u8"квадрата")
                              : (row ? "row" : col ? "column"
                                                   : "box");
        return std::to_string(step.value) + (bg ? u8" може да е само в " : " can only go in ") +
               coordinate(step.cell) + (bg ? u8" в " : " in this ") + unit + ".";
    }
    std::string evidence;
    for (int cell : step.cells)
        evidence += (evidence.empty() ? "" : ", ") + coordinate(cell);
    if (step.technique == Technique::NakedPair)
    {
        std::string digits;
        for (int v = 1; v <= 9; ++v)
            if (step.digits & (1u << v))
                digits += (digits.empty() ? "" : "/") + std::to_string(v);
        return (bg ? u8"Гола двойка: " : "Naked pair: ") + evidence + " (" + digits + ")" +
               (bg ? u8" имат еднакви два кандидата. Премахваме ги от другите клетки в групата: " : " share exactly two candidates. Remove those from other cells in the unit: ") +
               std::to_string(step.eliminations.size()) + (bg ? u8" елиминации." : " eliminations.");
    }
    return "X-Wing: " + std::to_string(step.value) + (bg ? u8" е ограничено до " : " is confined to ") +
           evidence + (bg ? u8" в два реда/колони. Премахваме го по срещуположните колони/редове: " : " in two rows/columns. Remove it along the opposite columns/rows: ") +
           std::to_string(step.eliminations.size()) + (bg ? u8" елиминации." : " eliminations.");
}
