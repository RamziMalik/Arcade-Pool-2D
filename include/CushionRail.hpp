#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include "PoolBall.hpp"

class CushionRail {
private:
    sf::FloatRect bounds;
    sf::Vector2f normal;
    float restitutionFactor;
    sf::RectangleShape shape;

public:
    CushionRail(sf::FloatRect rectBounds, sf::Vector2f normVector, float restitution = 0.85f)
        : bounds(rectBounds), normal(normVector), restitutionFactor(restitution)
    {
        shape.setPosition(bounds.left, bounds.top);
        shape.setSize(sf::Vector2f(bounds.width, bounds.height));
        shape.setFillColor(sf::Color(18, 95, 48));
        shape.setOutlineThickness(1.0f);
        shape.setOutlineColor(sf::Color(10, 60, 30));
    }

    bool checkOverlap(const PoolBall& ball) const {
        if (!ball.getIsActive()) return false;

        sf::Vector2f pos = ball.getPosition();
        float r = ball.getRadius();

        float closestX = std::max(bounds.left, std::min(pos.x, bounds.left + bounds.width));
        float closestY = std::max(bounds.top, std::min(pos.y, bounds.top + bounds.height));

        float dx = pos.x - closestX;
        float dy = pos.y - closestY;

        return (dx * dx + dy * dy) <= (r * r);
    }

    sf::Vector2f getNormal() const { return normal; }
    float getRestitution() const { return restitutionFactor; }
    sf::FloatRect getBounds() const { return bounds; }

    void draw(sf::RenderWindow& window) const {
        window.draw(shape);
    }
};