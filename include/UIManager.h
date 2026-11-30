#pragma once

#include "Button.h"
#include "GenerationTask.h"
#include "Localization.h"
#include "ScoreManager.h"

#include <filesystem>
#include <optional>
#include <vector>

class UIManager
{
public:
    UIManager(const std::filesystem::path &fontPath, const std::filesystem::path &scorePath);
    void run();

private:
    static constexpr float BoardX = 40.f;
    static constexpr float BoardY = 160.f;
    static constexpr float CellSize = 60.f;

    sf::Font font_;
    sf::RenderWindow window_;
    Localization localization_;
    ScoreManager scores_;
    bool scoresLoadFailed_ = false;
    bool scoresDirty_ = false;
    bool newBestTime_ = false;
    std::optional<Game> game_;
    bool showingMenu_ = true;
    bool generating_ = false;
    bool notesMode_ = false;
    GenerationTask generation_;
    Button undoButton_{{620, 606}, {156, 40}, ""};
    Button redoButton_{{792, 606}, {156, 40}, ""};
    Button notesButton_{{620, 658}, {156, 40}, ""};
    Button replayButton_{{792, 658}, {156, 40}, ""};
    Button previousButton_{{620, 710}, {156, 40}, ""};
    Button nextButton_{{792, 710}, {156, 40}, ""};
    Button traceButton_{{40, 820}, {250, 40}, ""};
    Button cancelButton_{{700, 620}, {180, 48}, ""};
    std::vector<Button> difficultyButtons_;
    std::vector<Button> numberButtons_;
    Button newGameButton_;
    Button resumeButton_;
    Button checkButton_;
    Button eraseButton_;
    Button hintButton_;
    Button submitButton_;
    Button languageButton_;
    TextKey messageKey_ = TextKey::ChooseToStart;
    sf::Color messageColor_{75, 91, 114};
    sf::Clock feedbackClock_;
    int feedbackRow_ = -1;
    int feedbackColumn_ = -1;
    bool feedbackCorrect_ = false;

    void handleEvent(const sf::Event &event);
    void handleClick(sf::Vector2f point);
    void handleKey(sf::Keyboard::Key key);
    void startGame(Difficulty difficulty);
    void pollGeneration();
    void cancelGeneration();
    void toggleReplay();
    void enterNumber(int value);
    void showResult(GameResult result);
    void checkSelectedCell();
    void clearFeedback();
    void updateButtons();
    void updateLocalizedTexts();
    sf::String text(TextKey key) const;
    sf::String messageText() const;
    sf::String bestTimeText(Difficulty difficulty) const;
    sf::String wrapText(const sf::String &message, float maxWidth, unsigned int size) const;
    void draw();
    void drawMenu(sf::Vector2f mouse);
    void drawGame(sf::Vector2f mouse);
    void drawBoard();
    void drawText(const sf::String &text, sf::Vector2f position,
                  unsigned int size = 18, sf::Color color = sf::Color(35, 53, 79));
};
