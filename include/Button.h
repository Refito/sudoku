#pragma once

#include <SFML/Graphics.hpp>

class Button
{
public:
    enum class Icon
    {
        None,
        Globe
    };
    enum class Style
    {
        Normal,
        Emphasized
    };

    Button(sf::Vector2f position, sf::Vector2f size, const sf::String &label, Icon icon = Icon::None);

    void setLabel(const sf::String &label);
    void setEnabled(bool enabled);
    bool contains(sf::Vector2f point) const;
    void draw(sf::RenderTarget &target, const sf::Font &font,
              sf::Vector2f mouse, Style style = Style::Normal) const;

private:
    sf::FloatRect bounds_;
    sf::String label_;
    bool enabled_ = true;
    Icon icon_;
};
