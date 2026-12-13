#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include "ArenaBoard.hpp"
#include "PhysicsSolver.hpp"
#include "PoolBall.hpp"
#include "ScoreHUD.hpp"

class AimingSystem
{
private:
    float aimAngle;
    sf::Vector2f aimDirection;
    float powerLevel;
    bool isCharging;
    sf::Vector2f dragAnchorPos;
    sf::Vector2f currentMousePos;
    sf::VertexArray trajectoryLine;
    sf::RectangleShape cueShape;

    static constexpr float MIN_DRAG_DIST = 12.0f;
    static constexpr float MAX_DRAG_DIST = 165.0f;
    static constexpr float MIN_LAUNCH_SPD = 160.0f;
    static constexpr float MAX_LAUNCH_SPD = 1550.0f;
    static constexpr float PI = 3.14159265f;

    static void appendDashedLine(sf::VertexArray &lines, sf::Vector2f p1, sf::Vector2f p2,
                                 sf::Color color, float dashLen = 8.0f, float gapLen = 6.0f)
    {
        sf::Vector2f diff = p2 - p1;
        float totalLen = std::hypot(diff.x, diff.y);
        if (totalLen < 1.0f)
            return;

        sf::Vector2f dir = diff / totalLen;
        float dist = 0.0f;
        while (dist < totalLen)
        {
            float segEnd = std::min(dist + dashLen, totalLen);
            lines.append(sf::Vertex(p1 + dir * dist, color));
            lines.append(sf::Vertex(p1 + dir * segEnd, color));
            dist += dashLen + gapLen;
        }
    }

public:
    AimingSystem()
        : aimAngle(0.0f),
          aimDirection(1.0f, 0.0f),
          powerLevel(0.0f),
          isCharging(false),
          dragAnchorPos(0.0f, 0.0f),
          currentMousePos(0.0f, 0.0f),
          trajectoryLine(sf::Lines)
    {
        float stickLength = 155.0f;
        float stickThickness = 5.0f;
        cueShape.setSize(sf::Vector2f(stickLength, stickThickness));
        cueShape.setOrigin(0.0f, stickThickness * 0.5f);
        cueShape.setFillColor(sf::Color(215, 165, 95));
        cueShape.setOutlineThickness(1.0f);
        cueShape.setOutlineColor(sf::Color(70, 42, 18));
    }

    void reset(sf::Vector2f defaultMousePos = sf::Vector2f(0.0f, 0.0f))
    {
        aimAngle = 0.0f;
        aimDirection = sf::Vector2f(1.0f, 0.0f);
        powerLevel = 0.0f;
        isCharging = false;
        dragAnchorPos = defaultMousePos;
        currentMousePos = defaultMousePos;
        trajectoryLine.clear();
    }

    void setCurrentMousePos(sf::Vector2f mousePos)
    {
        currentMousePos = mousePos;
    }

    sf::Vector2f getCurrentMousePos() const
    {
        return currentMousePos;
    }

    void setAimDirection(sf::Vector2f dir)
    {
        float len = std::hypot(dir.x, dir.y);
        if (len > 0.0001f)
        {
            aimDirection = dir / len;
            aimAngle = std::atan2(aimDirection.y, aimDirection.x);
        }
    }

    void updateAim(sf::Vector2f mousePos, sf::Vector2f cuePos)
    {
        currentMousePos = mousePos;
        sf::Vector2f toMouse = mousePos - cuePos;
        float dist = std::hypot(toMouse.x, toMouse.y);
        if (dist > 1.0f)
        {
            aimDirection = toMouse / dist;
            aimAngle = std::atan2(aimDirection.y, aimDirection.x);
        }
    }

    void startCharge(sf::Vector2f anchorPos)
    {
        isCharging = true;
        dragAnchorPos = anchorPos;
        currentMousePos = anchorPos;
        powerLevel = 0.0f;
    }

    void startCharge()
    {
        startCharge(currentMousePos);
    }

    void updateCharge(sf::Vector2f mousePos)
    {
        currentMousePos = mousePos;
        if (!isCharging)
        {
            powerLevel = 0.0f;
            return;
        }

        sf::Vector2f pullVec = dragAnchorPos - currentMousePos;
        float pullDist = std::hypot(pullVec.x, pullVec.y);

        if (pullDist < MIN_DRAG_DIST)
        {
            powerLevel = 0.0f;
            return;
        }

        float clampedDist = std::min(pullDist, +MAX_DRAG_DIST);
        powerLevel = (clampedDist - MIN_DRAG_DIST) / (MAX_DRAG_DIST - MIN_DRAG_DIST);
    }

    void cancelCharge()
    {
        isCharging = false;
        powerLevel = 0.0f;
    }

    bool executeStrike(PoolBall &cueBall)
    {
        if (!cueBall.getIsActive() || cueBall.isMoving() || powerLevel <= 0.0f)
            return false;

        float clampedRatio = std::max(0.0f, std::min(1.0f, powerLevel));
        float launchSpeed = MIN_LAUNCH_SPD + clampedRatio * (MAX_LAUNCH_SPD - MIN_LAUNCH_SPD);
        cueBall.setVelocity(aimDirection * launchSpeed);
        isCharging = false;
        powerLevel = 0.0f;
        return true;
    }

    bool executeStrike(PoolBall &cueBall, sf::Vector2f direction, float customPower)
    {
        float dirLen = std::hypot(direction.x, direction.y);
        if (dirLen <= 0.0001f || customPower <= 0.0f)
            return false;

        setAimDirection(direction);
        powerLevel = std::max(0.0f, std::min(1.0f, customPower));
        return executeStrike(cueBall);
    }

    void drawTrajectory(sf::RenderWindow &window, const PoolBall &cueBall,
                        const std::vector<PoolBall> &balls, const ArenaBoard &board,
                        const PhysicsSolver &physics)
    {
        TrajectoryPreview preview = physics.predictTrajectory(cueBall, balls, board, aimDirection);
        if (!preview.valid)
            return;

        trajectoryLine.clear();
        appendDashedLine(trajectoryLine, preview.startPos, preview.ghostBallPos,
                         sf::Color(255, 255, 255, 190), 8.0f, 5.0f);

        if (preview.hitBall && preview.hasCueDeflection)
        {
            appendDashedLine(trajectoryLine, preview.ghostBallPos, preview.cueDeflectionEnd,
                             sf::Color(120, 225, 255, 165), 5.0f, 5.0f);
        }
        else if (preview.hitRail)
        {
            appendDashedLine(trajectoryLine, preview.ghostBallPos, preview.railBounceEnd,
                             sf::Color(150, 235, 180, 175), 6.0f, 5.0f);
        }

        window.draw(trajectoryLine);

        float cueRadius = cueBall.getRadius();
        sf::CircleShape ghostCircle(cueRadius);
        ghostCircle.setOrigin(cueRadius, cueRadius);
        ghostCircle.setPosition(preview.ghostBallPos);
        ghostCircle.setFillColor(sf::Color(255, 255, 255, 35));
        ghostCircle.setOutlineThickness(1.6f);
        ghostCircle.setOutlineColor(sf::Color(255, 255, 255, 200));
        window.draw(ghostCircle);

        if (preview.hitBall)
        {
            sf::VertexArray targetLine(sf::Lines, 2);
            targetLine[0] = sf::Vertex(preview.targetBallPos, sf::Color(255, 220, 60, 230));
            targetLine[1] = sf::Vertex(preview.targetBounceEnd, sf::Color(255, 220, 60, 40));
            window.draw(targetLine);
        }
    }

    void draw(sf::RenderWindow &window, const PoolBall &cueBall,
              const std::vector<PoolBall> &balls, const ArenaBoard &board,
              const PhysicsSolver &physics)
    {
        if (!cueBall.getIsActive())
            return;

        drawTrajectory(window, cueBall, balls, board, physics);

        sf::Vector2f cuePos = cueBall.getPosition();
        float cueRadius = cueBall.getRadius();
        bool charging = isCharging && powerLevel > 0.0f;
        sf::Color powerColor = ScoreHUD::powerColor(charging ? powerLevel : 0.0f);

        float pullbackDistance = cueRadius + 8.0f + (charging ? (powerLevel * 75.0f) : 0.0f);
        sf::Vector2f stickTipPos = cuePos - aimDirection * pullbackDistance;

        if (charging)
        {
            sf::VertexArray slingLine(sf::Lines, 2);
            slingLine[0] = sf::Vertex(cuePos, sf::Color(powerColor.r, powerColor.g, powerColor.b, 140));
            slingLine[1] = sf::Vertex(stickTipPos, powerColor);
            window.draw(slingLine);

            sf::CircleShape tensionRing(cueRadius + 4.0f + powerLevel * 5.0f);
            tensionRing.setOrigin(tensionRing.getRadius(), tensionRing.getRadius());
            tensionRing.setPosition(cuePos);
            tensionRing.setFillColor(sf::Color::Transparent);
            tensionRing.setOutlineThickness(1.5f);
            tensionRing.setOutlineColor(powerColor);
            window.draw(tensionRing);
        }

        cueShape.setPosition(stickTipPos);
        float angleDeg = std::atan2(-aimDirection.y, -aimDirection.x) * 180.0f / PI;
        cueShape.setRotation(angleDeg);
        window.draw(cueShape);
    }

    float getAimAngle() const { return aimAngle; }
    sf::Vector2f getAimDirection() const { return aimDirection; }
    float getPowerLevel() const { return powerLevel; }
    bool getIsCharging() const { return isCharging; }
};
