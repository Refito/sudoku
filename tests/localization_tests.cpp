#include "TestSupport.h"
#include "Localization.h"

#include <iostream>
#include <stdexcept>

int main()
{
    try
    {
        Localization english;
        Localization bulgarian(Language::Bulgarian);
        require(english.getLanguage() == Language::English, "Default language must be English.");
        for (int index = 0; index < static_cast<int>(TextKey::Count); ++index)
        {
            TextKey key = static_cast<TextKey>(index);
            require(!english.get(key).empty(), "Missing English translation.");
            require(!bulgarian.get(key).empty(), "Missing Bulgarian translation.");
            require(english.get(key) != bulgarian.get(key), "Untranslated interface text.");
        }
        require(bulgarian.get(TextKey::Check) == u8"Провери", "Incorrect Bulgarian Check label.");
        require(bulgarian.get(TextKey::Hint) == u8"Подсказка", "Incorrect Bulgarian Hint label.");
        require(bulgarian.get(Localization::difficultyKey(Difficulty::Expert)) == u8"Експерт",
                "Difficulty translation failed.");
        TextKey currentMessage = Localization::resultKey(GameResult::Incorrect);
        require(english.get(currentMessage) == "There is an incorrect number.", "Wrong result mapping.");
        english.toggleLanguage();
        require(english.getLanguage() == Language::Bulgarian, "Toggle to Bulgarian failed.");
        require(english.get(currentMessage) == u8"Има неправилно число.", "Existing message not translated.");
        english.toggleLanguage();
        require(english.get(currentMessage) == "There is an incorrect number.", "Toggle back failed.");

        const GameResult results[]{GameResult::Success, GameResult::NoSelection, GameResult::FixedCell,
                                   GameResult::EmptyCell, GameResult::NoAttempts, GameResult::Correct, GameResult::Incorrect,
                                   GameResult::Incomplete, GameResult::Won, GameResult::Finished, GameResult::NoHistory, GameResult::Replaying, GameResult::NoLogicalMove, GameResult::InvalidValue};
        for (GameResult result : results)
            require(!bulgarian.get(Localization::resultKey(result)).empty(), "Missing game result message.");

        bool rejected = false;
        try
        {
            english.get(TextKey::Count);
        }
        catch (const std::out_of_range &)
        {
            rejected = true;
        }
        require(rejected, "Invalid translation key accepted.");
        std::cout << "All localization tests passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
