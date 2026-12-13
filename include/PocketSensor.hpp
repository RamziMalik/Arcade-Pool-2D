#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <functional>
#include <vector>
#include "PoolBall.hpp"

class PocketSensor {
private:
    sf::Vector2f centerPos;
    float captureRadius;
    sf::CircleShape holeShape;
    sf::CircleShape rimShape;
    std::vector<std::function<void(int, bool)>> observers;

public:
    PocketSensor(sf::Vector2f center, float radius = 22.0f)
        : centerPos(center), captureRadius(radius)
    {
        float rimRadius = radius + 4.0f;
        rimShape.setRadius(rimRadius);
        rimShape.setOrigin(rimRadius, rimRadius);
        rimShape.setPosition(centerPos);
        rimShape.setFillColor(sf::Color(60, 45, 30));

        holeShape.setRadius(captureRadius);
        holeShape.setOrigin(captureRadius, captureRadius);
        holeShape.setPosition(centerPos);
        holeShape.setFillColor(sf::Color(15, 15, 15));
        holeShape.setOutlineThickness(2.0f);
        holeShape.setOutlineColor(sf::Color(40, 40, 40));
    }

    void addObserver(std::function<void(int, bool)> obs) {
        observers.push_back(std::move(obs));
    }

    bool isBallCaptured(const PoolBall& ball) const {
        if (!ball.getIsActive()) return false;
        sf::Vector2f d = ball.getPosition() - centerPos;
        return (d.x * d.x + d.y * d.y) < (captureRadius * captureRadius);
    }

    bool checkAndNotify(PoolBall& ball) const {
        if (!isBallCaptured(ball)) return false;
        int id = ball.getBallID();
        bool isCue = ball.getIsCueBall();
        ball.setActive(false);
        for (const auto& obs : observers) obs(id, isCue);
        return true;
    }

    sf::Vector2f getCenter() const { return centerPos; }
    float getCaptureRadius() const { return captureRadius; }

    void draw(sf::RenderWindow& window) const {
        window.draw(rimShape);
        window.draw(holeShape);
    }
};