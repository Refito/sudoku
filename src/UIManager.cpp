#include "UIManager.h"

#include <iomanip>
#include <algorithm>
#include <sstream>

namespace
{
    const Difficulty Levels[]{Difficulty::Easy, Difficulty::Medium, Difficulty::Hard, Difficulty::Expert};

    std::string timeText(long long seconds)
    {
        std::ostringstream text;
        text << seconds / 60 << ':' << std::setw(2) << std::setfill('0') << seconds % 60;
        return text.str();
    }
}

UIManager::UIManager(const std::filesystem::path &fontPath, const std::filesystem::path &scorePath)
    : font_(fontPath),
      window_(sf::VideoMode({1000, 1000}), "Sudoku", sf::Style::Titlebar | sf::Style::Close),
      scores_(scorePath),
      newGameButton_({800, 40}, {160, 44}, ""),
      resumeButton_({340, 620}, {320, 48}, ""),
      checkButton_({620, 480}, {156, 48}, ""),
      eraseButton_({792, 480}, {156, 48}, ""),
      hintButton_({620, 544}, {156, 48}, ""),
      submitButton_({792, 544}, {156, 48}, ""),
      languageButton_({684, 40}, {100, 44}, "", Button::Icon::Globe)
{
    scoresLoadFailed_ = !scores_.load();
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);
    for (int index = 0; index < 4; ++index)
    {
        difficultyButtons_.emplace_back(sf::Vector2f(340.f, 260.f + index * 80.f),
                                        sf::Vector2f(320.f, 56.f), "");
    }
    for (int number = 1; number <= 9; ++number)
    {
        int index = number - 1;
        numberButtons_.emplace_back(sf::Vector2f(620.f + (index % 3) * 112.f,
                                                 240.f + (index / 3) * 72.f),
                                    sf::Vector2f(104.f, 56.f), std::to_string(number));
    }
    updateLocalizedTexts();
}

void UIManager::run()
{
    while (window_.isOpen())
    {
        while (auto event = window_.pollEvent())
        {
            handleEvent(*event);
            if (!window_.isOpen())
                break;
        }
        pollGeneration();
        if (window_.isOpen())
            draw();
    }
}

void UIManager::handleEvent(const sf::Event &event)
{
    if (event.is<sf::Event::Closed>())
    {
        cancelGeneration();
        window_.close();
    }
    else if (const auto *click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
            handleClick(window_.mapPixelToCoords(click->position));
    }
    else if (const auto *key = event.getIf<sf::Event::KeyPressed>())
        handleKey(key->code);
    else if (const auto *text = event.getIf<sf::Event::TextEntered>())
    {
        if (!showingMenu_ && game_ && text->unicode >= U'1' && text->unicode <= U'9')
        {
            clearFeedback();
            enterNumber(static_cast<int>(text->unicode - U'0'));
        }
    }
}

void UIManager::startGame(Difficulty difficulty)
{
    try
    {
        generation_.start(difficulty);
        generating_ = true;
        clearFeedback();
    }
    catch (const std::exception &)
    {
        generating_ = false;
        messageKey_ = TextKey::GenerationFailed;
        messageColor_ = sf::Color(166, 48, 54);
    }
}

void UIManager::cancelGeneration()
{
    generation_.cancel();
    generating_ = false;
}

void UIManager::pollGeneration()
{
    if (!generating_ || !generation_.ready())
        return;
    generating_ = false;
    try
    {
        auto next = generation_.take();
        game_ = std::move(*next);
        notesMode_ = false;
        newBestTime_ = false;
        showingMenu_ = false;
        clearFeedback();
    }
    catch (const std::exception &)
    {
        messageKey_ = TextKey::GenerationFailed;
        messageColor_ = sf::Color(166, 48, 54);
    }
    updateButtons();
}

void UIManager::enterNumber(int value)
{
    showResult(notesMode_ ? game_->toggleNote(value) : game_->enterValue(value));
}

void UIManager::toggleReplay()
{
    if (game_->isReplaying())
        game_->endReplay();
    else
        game_->beginReplay();
    clearFeedback();
    updateButtons();
}

void UIManager::handleClick(sf::Vector2f point)
{
    if (languageButton_.contains(point))
    {
        localization_.toggleLanguage();
        updateLocalizedTexts();
        return;
    }
    if (showingMenu_)
    {
        if (generating_ && cancelButton_.contains(point))
        {
            cancelGeneration();
            clearFeedback();
            return;
        }
        for (int index = 0; index < 4; ++index)
        {
            if (difficultyButtons_[index].contains(point))
            {
                startGame(Levels[index]);
                return;
            }
        }
        if (game_ && resumeButton_.contains(point))
        {
            cancelGeneration();
            showingMenu_ = false;
            clearFeedback();
        }
        return;
    }
    if (!game_)
        return;
    if (newGameButton_.contains(point))
    {
        showingMenu_ = true;
        clearFeedback();
        return;
    }
    updateButtons();
    if (traceButton_.contains(point))
    {
        game_->beginLogicalReplay();
        clearFeedback();
        return;
    }
    if (undoButton_.contains(point))
    {
        clearFeedback();
        showResult(game_->undo());
        return;
    }
    if (redoButton_.contains(point))
    {
        clearFeedback();
        showResult(game_->redo());
        return;
    }
    if (notesButton_.contains(point))
    {
        notesMode_ = !notesMode_;
        return;
    }
    if (replayButton_.contains(point))
    {
        toggleReplay();
        return;
    }
    if (game_->isReplaying())
    {
        if (previousButton_.contains(point))
            game_->stepReplay(-1);
        if (nextButton_.contains(point))
            game_->stepReplay(1);
        return;
    }
    if (sf::FloatRect({BoardX, BoardY}, {CellSize * 9, CellSize * 9}).contains(point))
    {
        int row = static_cast<int>((point.y - BoardY) / CellSize);
        int column = static_cast<int>((point.x - BoardX) / CellSize);
        if (game_->selectCell(row, column))
            clearFeedback();
        return;
    }
    updateButtons();
    for (int index = 0; index < 9; ++index)
    {
        if (numberButtons_[index].contains(point))
        {
            clearFeedback();
            enterNumber(index + 1);
            return;
        }
    }
    if (checkButton_.contains(point))
        checkSelectedCell();
    else if (eraseButton_.contains(point))
    {
        clearFeedback();
        showResult(game_->erase());
    }
    else if (hintButton_.contains(point))
    {
        clearFeedback();
        showResult(game_->hint());
    }
    else if (submitButton_.contains(point))
        showResult(game_->submit());
}

void UIManager::handleKey(sf::Keyboard::Key key)
{
    if (key == sf::Keyboard::Key::Escape)
    {
        if (generating_)
        {
            cancelGeneration();
            clearFeedback();
            return;
        }
        if (game_ && game_->isReplaying())
        {
            toggleReplay();
            return;
        }
        if (game_)
        {
            showingMenu_ = !showingMenu_;
            clearFeedback();
        }
        return;
    }
    if (showingMenu_ || !game_)
        return;
    if (key == sf::Keyboard::Key::R)
    {
        toggleReplay();
        return;
    }
    if (game_->isReplaying())
    {
        if (key == sf::Keyboard::Key::Left)
            game_->stepReplay(-1);
        if (key == sf::Keyboard::Key::Right)
            game_->stepReplay(1);
        return;
    }
    if (key == sf::Keyboard::Key::N)
    {
        notesMode_ = !notesMode_;
        return;
    }
    if (key == sf::Keyboard::Key::Z)
    {
        clearFeedback();
        showResult(game_->undo());
        return;
    }
    if (key == sf::Keyboard::Key::Y)
    {
        clearFeedback();
        showResult(game_->redo());
        return;
    }
    if (key == sf::Keyboard::Key::H)
    {
        clearFeedback();
        showResult(game_->hint());
        return;
    }
    if (key == sf::Keyboard::Key::Backspace || key == sf::Keyboard::Key::Delete)
    {
        clearFeedback();
        showResult(game_->erase());
    }
    else if (key == sf::Keyboard::Key::Enter)
        showResult(game_->submit());
    else
    {
        int row = game_->getSelectedRow();
        int column = game_->getSelectedColumn();
        if (row == -1)
            return;
        if (key == sf::Keyboard::Key::Left)
            --column;
        else if (key == sf::Keyboard::Key::Right)
            ++column;
        else if (key == sf::Keyboard::Key::Up)
            --row;
        else if (key == sf::Keyboard::Key::Down)
            ++row;
        else
            return;
        if (game_->selectCell(row, column))
            clearFeedback();
    }
}

void UIManager::clearFeedback()
{
    feedbackRow_ = -1;
    messageColor_ = sf::Color(75, 91, 114);
    if (showingMenu_)
        messageKey_ = game_ ? TextKey::ChooseOrResume : TextKey::ChooseToStart;
    else
        messageKey_ = game_ && game_->isWon() ? TextKey::PuzzleCompleted : TextKey::SelectThenEnter;
}

void UIManager::showResult(GameResult result)
{
    messageColor_ = sf::Color(75, 91, 114);
    messageKey_ = Localization::resultKey(result);
    if (result == GameResult::Won)
    {
        newBestTime_ = scores_.recordTime(game_->getDifficulty(), game_->getElapsedSeconds());
        scoresDirty_ = scoresDirty_ || newBestTime_;
        if (scoresDirty_)
        {
            scoresDirty_ = !scores_.save();
            if (!scoresDirty_)
                scoresLoadFailed_ = false;
        }
    }
    if (result == GameResult::Correct || result == GameResult::Won)
        messageColor_ = sf::Color(30, 119, 75);
    if (result == GameResult::Incorrect || result == GameResult::Incomplete)
        messageColor_ = sf::Color(166, 48, 54);
    updateButtons();
}

void UIManager::checkSelectedCell()
{
    auto result = game_->check();
    showResult(result);
    if (result == GameResult::Correct || result == GameResult::Incorrect)
    {
        feedbackRow_ = game_->getSelectedRow();
        feedbackColumn_ = game_->getSelectedColumn();
        feedbackCorrect_ = result == GameResult::Correct;
        (void)feedbackClock_.restart();
    }
}

void UIManager::updateButtons()
{
    if (!game_)
        return;
    bool playing = !game_->isWon() && !game_->isReplaying();
    undoButton_.setEnabled(game_->canUndo());
    redoButton_.setEnabled(game_->canRedo());
    notesButton_.setEnabled(playing);
    replayButton_.setEnabled(game_->isReplaying() || game_->historySize() > 0);
    traceButton_.setEnabled(!game_->getAnalysis().steps.empty());
    replayButton_.setLabel(text(game_->isReplaying() ? TextKey::ExitReplay : TextKey::Replay));
    previousButton_.setEnabled(game_->isReplaying() && game_->replayPosition() > 0);
    nextButton_.setEnabled(game_->isReplaying() && game_->replayPosition() < game_->replayLength());
    for (auto &button : numberButtons_)
        button.setEnabled(playing);
    eraseButton_.setEnabled(playing);
    checkButton_.setEnabled(playing && game_->getChecksLeft() > 0);
    hintButton_.setEnabled(playing && game_->getHintsLeft() > 0);
    submitButton_.setEnabled(playing);
    checkButton_.setLabel(text(TextKey::Check) + " (" + std::to_string(game_->getChecksLeft()) + ")");
    hintButton_.setLabel(text(TextKey::Hint) + " (" + std::to_string(game_->getHintsLeft()) + ")");
}

sf::String UIManager::text(TextKey key) const
{
    std::string utf8 = localization_.get(key);
    return sf::String::fromUtf8(utf8.begin(), utf8.end());
}

sf::String UIManager::messageText() const
{
    sf::String message = text(messageKey_);
    if (game_ && !showingMenu_ && game_->getLastHint() &&
        (messageKey_ == TextKey::Done || game_->isReplaying()))
    {
        auto explanation = localization_.explain(*game_->getLastHint());
        message = sf::String::fromUtf8(explanation.begin(), explanation.end());
    }
    if (messageKey_ == TextKey::Won && game_)
        message += timeText(game_->getElapsedSeconds());
    return message;
}

sf::String UIManager::bestTimeText(Difficulty difficulty) const
{
    auto best = scores_.getBestTime(difficulty);
    return best ? sf::String(timeText(*best)) : text(TextKey::NoRecord);
}

void UIManager::updateLocalizedTexts()
{
    window_.setTitle(text(TextKey::Title));
    languageButton_.setLabel(text(TextKey::LanguageCode));
    newGameButton_.setLabel(text(TextKey::NewGame));
    resumeButton_.setLabel(text(TextKey::ResumeGame));
    traceButton_.setLabel(text(TextKey::SolverTrace));
    undoButton_.setLabel(text(TextKey::Undo));
    redoButton_.setLabel(text(TextKey::Redo));
    notesButton_.setLabel(text(TextKey::Notes));
    previousButton_.setLabel(text(TextKey::Previous));
    nextButton_.setLabel(text(TextKey::Next));
    cancelButton_.setLabel(text(TextKey::Cancel));
    eraseButton_.setLabel(text(TextKey::Erase));
    submitButton_.setLabel(text(TextKey::Submit));
    for (int index = 0; index < 4; ++index)
        difficultyButtons_[index].setLabel(text(Localization::difficultyKey(Levels[index])));
    updateButtons();
}

void UIManager::drawText(const sf::String &text, sf::Vector2f position,
                         unsigned int size, sf::Color color)
{
    sf::Text label(font_, text, size);
    label.setPosition(position);
    label.setFillColor(color);
    window_.draw(label);
}

void UIManager::draw()
{
    window_.clear(sf::Color(246, 248, 252));
    sf::Vector2f mouse(-1.f, -1.f);
    if (window_.hasFocus())
        mouse = window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
    drawText(text(TextKey::Title), {40, 24}, 38);
    drawText(text(TextKey::Subtitle), {42, 80}, 18, sf::Color(91, 107, 129));
    languageButton_.draw(window_, font_, mouse);
    if (showingMenu_)
        drawMenu(mouse);
    else
        drawGame(mouse);
    window_.display();
}

void UIManager::drawMenu(sf::Vector2f mouse)
{
    drawText(text(TextKey::BestTimes), {40, 200}, 24);
    for (int index = 0; index < 4; ++index)
    {
        float y = 278.f + index * 80.f;
        drawText(text(Localization::difficultyKey(Levels[index])), {40, y}, 20);
        drawText(bestTimeText(Levels[index]), {40, y + 30}, 17, sf::Color(91, 107, 129));
    }
    drawText(text(TextKey::ChooseDifficulty), {340, 170}, 26);
    drawText(text(TextKey::UniqueSolution), {340, 213}, 17);
    for (auto &button : difficultyButtons_)
        button.draw(window_, font_, mouse);
    if (game_)
        resumeButton_.draw(window_, font_, mouse, Button::Style::Emphasized);
    if (generating_)
    {
        drawText(text(TextKey::Generating), {340, 710}, 17);
        cancelButton_.draw(window_, font_, mouse);
    }
    else
        drawText(messageText(), {40, 730}, 16, messageColor_);
    if (scoresDirty_)
        drawText(text(TextKey::ScoresSaveFailed), {40, 680}, 16, sf::Color(166, 48, 54));
    else if (scoresLoadFailed_)
        drawText(text(TextKey::ScoresLoadFailed), {40, 680}, 16, sf::Color(166, 48, 54));
}

void UIManager::drawGame(sf::Vector2f mouse)
{
    updateButtons();
    newGameButton_.draw(window_, font_, mouse);
    sf::String level = text(Localization::difficultyKey(game_->getDifficulty()));
    drawText(text(TextKey::DifficultyLabel) + ": " + level + "   |   " +
                 text(TextKey::TimeLabel) + ": " + timeText(game_->getElapsedSeconds()),
             {40, 120}, 20);
    drawText(text(game_->isReplaying() ? TextKey::Replay : game_->isWon() ? TextKey::Completed
                                                                          : TextKey::NextMove),
             {620, 166}, 20);
    drawText(text(TextKey::InputHelp), {620, 204}, 16);
    drawBoard();
    for (auto &button : numberButtons_)
        button.draw(window_, font_, mouse);
    drawText(text(TextKey::BestTime) + ": " + bestTimeText(game_->getDifficulty()), {620, 448}, 16);
    checkButton_.draw(window_, font_, mouse);
    eraseButton_.draw(window_, font_, mouse);
    hintButton_.draw(window_, font_, mouse);
    submitButton_.draw(window_, font_, mouse, Button::Style::Emphasized);
    traceButton_.draw(window_, font_, mouse);
    undoButton_.draw(window_, font_, mouse);
    redoButton_.draw(window_, font_, mouse);
    notesButton_.draw(window_, font_, mouse, notesMode_ ? Button::Style::Emphasized : Button::Style::Normal);
    replayButton_.draw(window_, font_, mouse);
    if (game_->isReplaying())
    {
        previousButton_.draw(window_, font_, mouse);
        nextButton_.draw(window_, font_, mouse);
        drawText(std::to_string(game_->replayPosition()) + " / " + std::to_string(game_->replayLength()), {40, 790}, 20);
    }
    drawText(text(TextKey::TraceLabel) + ": " + std::to_string(game_->getAnalysis().steps.size()), {40, 750}, 17);
    if (!game_->getAnalysis().solved)
        drawText(text(TextKey::NoLogicalMove), {40, 714}, 13);
    drawText(wrapText(messageText(), 328.f, 16), {620, 774}, 16, messageColor_);
    if (scoresDirty_)
        drawText(text(TextKey::ScoresSaveFailed), {40, 870}, 14, sf::Color(166, 48, 54));
    else if (newBestTime_)
        drawText(text(TextKey::NewBestTime), {40, 870}, 16, sf::Color(30, 119, 75));
    drawText(text(TextKey::KeyboardHelp), {40, 922}, 16);
    drawText(text(TextKey::LogicalHelp), {40, 950}, 16);
}

sf::String UIManager::wrapText(const sf::String &message, float maxWidth, unsigned int size) const
{
    sf::String wrapped;
    sf::String line;
    sf::String word;
    for (std::size_t index = 0; index <= message.getSize(); ++index)
    {
        if (index < message.getSize() && message[index] != U' ')
        {
            word += message[index];
            continue;
        }
        if (word.isEmpty())
            continue;
        sf::String candidate = line + (line.isEmpty() ? "" : " ") + word;
        sf::Text measure(font_, candidate, size);
        if (!line.isEmpty() && measure.getLocalBounds().size.x > maxWidth)
        {
            wrapped += line + "\n";
            line = word;
        }
        else
            line = candidate;
        word.clear();
    }
    return wrapped + line;
}

void UIManager::drawBoard()
{
    const auto &board = game_->getBoard();
    int selectedRow = game_->getSelectedRow();
    int selectedColumn = game_->getSelectedColumn();
    int selectedValue = selectedRow == -1 ? 0 : board.getValue(selectedRow, selectedColumn);
    for (int row = 0; row < 9; ++row)
    {
        for (int column = 0; column < 9; ++column)
        {
            sf::Vector2f position(BoardX + column * CellSize, BoardY + row * CellSize);
            sf::RectangleShape cell({CellSize, CellSize});
            cell.setPosition(position);
            sf::Color fill = sf::Color::White;
            if (selectedRow != -1)
            {
                if (row == selectedRow || column == selectedColumn ||
                    (row / 3 == selectedRow / 3 && column / 3 == selectedColumn / 3))
                    fill = sf::Color(237, 242, 250);
                if (selectedValue != 0 && board.getValue(row, column) == selectedValue)
                    fill = sf::Color(203, 221, 248);
                if (row == selectedRow && column == selectedColumn)
                    fill = sf::Color(162, 194, 242);
            }
            if (row == feedbackRow_ && column == feedbackColumn_ &&
                feedbackClock_.getElapsedTime().asSeconds() < 2.f)
                fill = feedbackCorrect_ ? sf::Color(191, 231, 210) : sf::Color(249, 199, 201);
            const auto &hint = game_->getLastHint();
            if (hint)
            {
                int index = row * 9 + column;
                if (std::find(hint->cells.begin(), hint->cells.end(), index) != hint->cells.end())
                    fill = sf::Color(210, 235, 211);
                for (const auto &e : hint->eliminations)
                    if (e.cell == index)
                        fill = sf::Color(255, 225, 198);
                if (hint->cell == index)
                    fill = sf::Color(157, 220, 180);
            }
            cell.setFillColor(fill);
            window_.draw(cell);
            int value = board.getValue(row, column);
            if (value != 0)
            {
                sf::Text number(font_, std::to_string(value), 29);
                number.setFillColor(board.isFixed(row, column) ? sf::Color(35, 53, 79) : sf::Color(40, 95, 185));
                auto bounds = number.getLocalBounds();
                number.setOrigin(bounds.position + bounds.size / 2.f);
                number.setPosition(position + sf::Vector2f(CellSize / 2.f, CellSize / 2.f));
                window_.draw(number);
            }
            else
            {
                int index = row * 9 + column;
                auto marks = game_->getNotes()[index];
                bool automatic = game_->getLastHint().has_value();
                if (automatic)
                    marks = game_->getCandidates()[index];
                for (int v = 1; v <= 9; ++v)
                {
                    bool eliminated = false;
                    if (automatic)
                        for (const auto &e : game_->getLastHint()->eliminations)
                            if (e.cell == index && e.value == v)
                                eliminated = true;
                    if ((marks & (1u << v)) || eliminated)
                        drawText(std::to_string(v), position + sf::Vector2f(6.f + (v - 1) % 3 * 18.f, 2.f + (v - 1) / 3 * 18.f), 12,
                                 eliminated ? sf::Color(190, 40, 40) : sf::Color(80, 100, 130));
                }
            }
        }
    }
    for (int index = 0; index <= 9; ++index)
    {
        float thickness = index % 3 == 0 ? 3.f : 1.f;
        sf::Color color = index % 3 == 0 ? sf::Color(68, 86, 112) : sf::Color(202, 212, 226);
        sf::RectangleShape horizontal({CellSize * 9 + 3.f, thickness});
        horizontal.setPosition({BoardX - 1.5f, BoardY + index * CellSize - thickness / 2.f});
        horizontal.setFillColor(color);
        window_.draw(horizontal);
        sf::RectangleShape vertical({thickness, CellSize * 9 + 3.f});
        vertical.setPosition({BoardX + index * CellSize - thickness / 2.f, BoardY - 1.5f});
        vertical.setFillColor(color);
        window_.draw(vertical);
    }
}
