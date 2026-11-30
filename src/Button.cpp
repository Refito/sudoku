#include "Button.h"
#include <cmath>

Button::Button(sf::Vector2f position, sf::Vector2f size, const sf::String &label, Icon icon)
    : bounds_(position, size), label_(label), icon_(icon)
{
}

void Button::setLabel(const sf::String &label) { label_ = label; }
void Button::setEnabled(bool enabled) { enabled_ = enabled; }

bool Button::contains(sf::Vector2f point) const
{
    return enabled_ && bounds_.contains(point);
}

void Button::draw(sf::RenderTarget &target, const sf::Font &font,
                  sf::Vector2f mouse, Style style) const
{
    sf::RectangleShape shape(bounds_.size);
    shape.setPosition(bounds_.position);
    const bool emphasized = style == Style::Emphasized;
    sf::Color fill = emphasized ? sf::Color(44, 94, 177) : sf::Color(239, 243, 249);
    if (!enabled_)
        fill = sf::Color(235, 237, 240);
    else if (contains(mouse))
        fill = emphasized ? sf::Color(32, 73, 144) : sf::Color(218, 230, 247);
    shape.setFillColor(fill);
    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(sf::Color(203, 213, 226));
    target.draw(shape);

    sf::Text text(font, label_, 18);
    text.setFillColor(!enabled_    ? sf::Color(145, 153, 165)
                      : emphasized ? sf::Color::White
                                   : sf::Color(35, 53, 79));
    const auto local = text.getLocalBounds();
    const auto center = bounds_.position + bounds_.size / 2.f;
    const auto characterSize = text.getCharacterSize();
    const auto cap = font.getGlyph(U'H', characterSize, false).bounds;
    const float baseline = center.y - (cap.position.y + cap.size.y / 2.f);
    text.setPosition({std::round(center.x - local.position.x - local.size.x / 2.f),
                      std::round(baseline - characterSize)});
    if (icon_ == Icon::Globe)
    {
        text.move({14.f, 0.f});
        sf::Vector2f center = bounds_.position + sf::Vector2f(22.f, bounds_.size.y / 2.f);
        sf::CircleShape globe(10.f);
        globe.setOrigin({10.f, 10.f});
        globe.setPosition(center);
        globe.setFillColor(sf::Color::Transparent);
        globe.setOutlineColor(text.getFillColor());
        globe.setOutlineThickness(1.3f);
        target.draw(globe);
        globe.setScale({0.45f, 1.f});
        target.draw(globe);
        sf::RectangleShape equator({20.f, 1.3f});
        equator.setPosition(center - sf::Vector2f(10.f, 0.65f));
        equator.setFillColor(text.getFillColor());
        target.draw(equator);
    }
    target.draw(text);
}
