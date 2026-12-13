#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>
#include "CushionRail.hpp"
#include "PocketSensor.hpp"

class ArenaBoard {
private:
    sf::FloatRect playArea;
    std::vector<CushionRail> rails;
    std::vector<PocketSensor> pockets;

    sf::RectangleShape outerFrame;
    sf::RectangleShape feltSurface;
    sf::VertexArray headStringLine;
    sf::CircleShape footSpot;
    sf::CircleShape headSpot;
    std::vector<sf::CircleShape> diamonds;

public:
    ArenaBoard() : headStringLine(sf::Lines, 2) {
        setupBoard();
    }

    void setupBoard() {
        playArea = sf::FloatRect(140.0f, 160.0f, 720.0f, 360.0f);
        float railThickness = 18.0f;
        float frameThickness = 42.0f;

        outerFrame.setPosition(playArea.left - frameThickness, playArea.top - frameThickness);
        outerFrame.setSize(sf::Vector2f(playArea.width + frameThickness * 2.0f,
                                        playArea.height + frameThickness * 2.0f));
        outerFrame.setFillColor(sf::Color(92, 48, 24));
        outerFrame.setOutlineThickness(6.0f);
        outerFrame.setOutlineColor(sf::Color(55, 28, 12));

        feltSurface.setPosition(playArea.left, playArea.top);
        feltSurface.setSize(sf::Vector2f(playArea.width, playArea.height));
        feltSurface.setFillColor(sf::Color(30, 130, 68));

        float headStringX = getHeadStringX();
        float centerY     = getCenterY();
        float footSpotX   = getFootSpotX();

        headStringLine[0] = sf::Vertex(sf::Vector2f(headStringX, playArea.top), sf::Color(255, 255, 255, 90));
        headStringLine[1] = sf::Vertex(sf::Vector2f(headStringX, playArea.top + playArea.height), sf::Color(255, 255, 255, 90));

        headSpot.setRadius(3.5f);
        headSpot.setOrigin(3.5f, 3.5f);
        headSpot.setPosition(headStringX, centerY);
        headSpot.setFillColor(sf::Color(220, 220, 220, 150));

        footSpot.setRadius(3.5f);
        footSpot.setOrigin(3.5f, 3.5f);
        footSpot.setPosition(footSpotX, centerY);
        footSpot.setFillColor(sf::Color(20, 20, 20, 180));

        rails.clear();
        rails.emplace_back(
            sf::FloatRect(playArea.left, playArea.top - railThickness, playArea.width, railThickness),
            sf::Vector2f(0.0f, 1.0f)
        );
        rails.emplace_back(
            sf::FloatRect(playArea.left, playArea.top + playArea.height, playArea.width, railThickness),
            sf::Vector2f(0.0f, -1.0f)
        );
        rails.emplace_back(
            sf::FloatRect(playArea.left - railThickness, playArea.top, railThickness, playArea.height),
            sf::Vector2f(1.0f, 0.0f)
        );
        rails.emplace_back(
            sf::FloatRect(playArea.left + playArea.width, playArea.top, railThickness, playArea.height),
            sf::Vector2f(-1.0f, 0.0f)
        );

        pockets.clear();
        float leftX   = playArea.left;
        float midX    = playArea.left + (playArea.width * 0.5f);
        float rightX  = playArea.left + playArea.width;
        float topY    = playArea.top;
        float bottomY = playArea.top + playArea.height;

        pockets.emplace_back(sf::Vector2f(leftX, topY), 23.0f);
        pockets.emplace_back(sf::Vector2f(midX, topY - 4.0f), 22.0f);
        pockets.emplace_back(sf::Vector2f(rightX, topY), 23.0f);
        pockets.emplace_back(sf::Vector2f(leftX, bottomY), 23.0f);
        pockets.emplace_back(sf::Vector2f(midX, bottomY + 4.0f), 22.0f);
        pockets.emplace_back(sf::Vector2f(rightX, bottomY), 23.0f);

        diamonds.clear();
        for (int i = 1; i <= 7; ++i) {
            if (i == 4) continue;
            float dx = playArea.left + (playArea.width / 8.0f) * i;
            for (int side = 0; side < 2; ++side) {
                sf::CircleShape d(3.0f, 4);
                d.setOrigin(3.0f, 3.0f);
                float dy = (side == 0) ? (playArea.top - 28.0f) : (playArea.top + playArea.height + 28.0f);
                d.setPosition(dx, dy);
                d.setFillColor(sf::Color(230, 210, 170));
                diamonds.push_back(d);
            }
        }
    }

    void addPocketObserver(const std::function<void(int, bool)>& obs) {
        for (auto& pocket : pockets) pocket.addObserver(obs);
    }

    void checkPockets(std::vector<PoolBall>& balls) const {
        for (auto& ball : balls) {
            if (!ball.getIsActive()) continue;
            for (const auto& pocket : pockets) {
                if (pocket.checkAndNotify(ball)) break;
            }
        }
    }

    bool isPositionValid(sf::Vector2f pos, float ballRadius = 12.0f) const {
        return (pos.x - ballRadius > playArea.left &&
                pos.x + ballRadius < playArea.left + playArea.width &&
                pos.y - ballRadius > playArea.top &&
                pos.y + ballRadius < playArea.top + playArea.height);
    }

    bool isPositionValid(sf::Vector2f pos, const std::vector<PoolBall>& balls, float ballRadius = 12.0f) const {
        if (!isPositionValid(pos, ballRadius)) return false;

        for (const auto& ball : balls) {
            if (!ball.getIsActive() || ball.getIsCueBall()) continue;
            sf::Vector2f d = pos - ball.getPosition();
            float minDist = ballRadius + ball.getRadius();
            if ((d.x * d.x + d.y * d.y) <= (minDist * minDist)) return false;
        }
        for (const auto& pocket : pockets) {
            sf::Vector2f d = pos - pocket.getCenter();
            float r = pocket.getCaptureRadius() + ballRadius;
            if ((d.x * d.x + d.y * d.y) <= (r * r)) return false;
        }
        return true;
    }

    void renderBoard(sf::RenderWindow& window) const {
        window.draw(outerFrame);
        window.draw(feltSurface);

        window.draw(headStringLine);
        window.draw(headSpot);
        window.draw(footSpot);

        for (const auto& rail : rails) {
            rail.draw(window);
        }
        for (const auto& d : diamonds) {
            window.draw(d);
        }
        for (const auto& pocket : pockets) {
            pocket.draw(window);
        }
    }

    const std::vector<CushionRail>& getRails() const { return rails; }
    const std::vector<PocketSensor>& getPockets() const { return pockets; }
    sf::FloatRect getPlayArea() const { return playArea; }

    float getHeadStringX() const { return playArea.left + (playArea.width * 0.25f); }
    float getFootSpotX() const   { return playArea.left + (playArea.width * 0.75f); }
    float getCenterY() const     { return playArea.top + (playArea.height * 0.5f); }
};