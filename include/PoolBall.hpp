#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <algorithm>
#include <string>
#include <fstream>

class PoolBall
{
private:
    int ballID;
    bool isCueBall;
    bool isActive;
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    float mass;

    sf::CircleShape shadowShape;
    sf::CircleShape bodyShape;
    sf::ConvexShape stripeShape;
    sf::CircleShape highlightShape;
    sf::CircleShape badgeShape;
    sf::Text numberText;
    bool hasFont;

    void buildCurvedStripe()
    {
        const int arcSteps = 8;
        const float maxAngle = 0.54f;
        stripeShape.setPointCount(arcSteps * 2);

        int idx = 0;
        for (int i = 0; i < arcSteps; ++i)
        {
            float t = static_cast<float>(i) / (arcSteps - 1);
            float theta = -maxAngle + t * (2.0f * maxAngle);
            stripeShape.setPoint(idx++, sf::Vector2f(radius * std::cos(theta), radius * std::sin(theta)));
        }
        for (int i = 0; i < arcSteps; ++i)
        {
            float t = static_cast<float>(i) / (arcSteps - 1);
            float theta = (3.14159265f - maxAngle) + t * (2.0f * maxAngle);
            stripeShape.setPoint(idx++, sf::Vector2f(radius * std::cos(theta), radius * std::sin(theta)));
        }
        stripeShape.setFillColor(getBallColor(ballID));
    }

    void setupVisuals()
    {
        bool isStriped = (ballID >= 9 && ballID <= 15);

        shadowShape.setRadius(radius);
        shadowShape.setOrigin(radius, radius);
        shadowShape.setFillColor(sf::Color(0, 0, 0, 70));

        bodyShape.setRadius(radius);
        bodyShape.setOrigin(radius, radius);
        bodyShape.setFillColor(isStriped ? sf::Color(245, 245, 245) : getBallColor(ballID));
        bodyShape.setOutlineThickness(1.0f);
        bodyShape.setOutlineColor(sf::Color(15, 15, 15, 160));

        if (isStriped)
        {
            buildCurvedStripe();
        }

        float hlRadius = radius * 0.28f;
        highlightShape.setRadius(hlRadius);
        highlightShape.setOrigin(hlRadius, hlRadius);
        highlightShape.setFillColor(sf::Color(255, 255, 255, 105));

        if (!isCueBall)
        {
            float badgeR = radius * 0.48f;
            badgeShape.setRadius(badgeR);
            badgeShape.setOrigin(badgeR, badgeR);
            badgeShape.setFillColor(sf::Color(248, 248, 248));

            const sf::Font &font = getSharedFont(hasFont);
            if (hasFont)
            {
                numberText.setFont(font);
                numberText.setString(std::to_string(ballID));
                numberText.setCharacterSize(static_cast<unsigned int>(radius * 0.78f));
                numberText.setFillColor(sf::Color(18, 18, 20));
                numberText.setStyle(sf::Text::Bold);

                sf::FloatRect tb = numberText.getLocalBounds();
                numberText.setOrigin(tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f);
            }
        }

        syncShapes();
    }

    void syncShapes()
    {
        shadowShape.setPosition(position.x + 2.5f, position.y + 3.0f);
        bodyShape.setPosition(position);
        stripeShape.setPosition(position);
        highlightShape.setPosition(position.x - radius * 0.34f, position.y - radius * 0.34f);
        badgeShape.setPosition(position);
        numberText.setPosition(position);
    }

public:
    static const sf::Font &getSharedFont(bool &isLoaded)
    {
        static sf::Font font;
        static bool loaded = false;
        static bool attempted = false;

        if (!attempted)
        {
            attempted = true;
            const char *fontPaths[] = {
                "assets/font.ttf",
                "../assets/font.ttf",
                "C:/Windows/Fonts/arialbd.ttf",
                "C:/Windows/Fonts/arial.ttf",
                "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf"};

            for (const char *path : fontPaths)
            {
                std::ifstream fileCheck(path);
                if (fileCheck.good() && font.loadFromFile(path))
                {
                    loaded = true;
                    break;
                }
            }
        }
        isLoaded = loaded;
        return font;
    }

    static sf::Color getBallColor(int id)
    {
        switch (id)
        {
        case 0:  return sf::Color(245, 245, 245);
        case 1:
        case 9:  return sf::Color(235, 190, 20);
        case 2:
        case 10: return sf::Color(25, 85, 195);
        case 3:
        case 11: return sf::Color(210, 40, 40);
        case 4:
        case 12: return sf::Color(115, 45, 155);
        case 5:
        case 13: return sf::Color(235, 110, 25);
        case 6:
        case 14: return sf::Color(25, 135, 65);
        case 7:
        case 15: return sf::Color(135, 30, 40);
        case 8:  return sf::Color(25, 25, 28);
        default: return sf::Color(200, 200, 200);
        }
    }

    PoolBall(int id, bool cue, sf::Vector2f pos, float r = 12.0f, float m = 1.0f)
        : ballID(id),
          isCueBall(cue),
          isActive(true),
          position(pos),
          velocity(0.0f, 0.0f),
          radius(r),
          mass(m),
          hasFont(false)
    {
        setupVisuals();
    }

    void integrateMotion(float dt)
    {
        if (!isActive || !isMoving())
            return;

        position += velocity * dt;
        syncShapes();
    }

    void applyFriction(float surfaceFriction, float dt)
    {
        if (!isActive || !isMoving())
            return;

        float damping = std::max(0.0f, 1.0f - surfaceFriction * dt);
        velocity *= damping;

        float speed = getSpeed();
        float rollingDrag = 24.0f * dt;
        if (speed <= rollingDrag || speed < 6.0f)
        {
            velocity = sf::Vector2f(0.0f, 0.0f);
        }
        else
        {
            velocity *= (speed - rollingDrag) / speed;
        }
    }

    void update(float dt, float surfaceFriction)
    {
        if (!isActive || !isMoving())
            return;

        integrateMotion(dt);
        applyFriction(surfaceFriction, dt);
    }

    void applyImpulse(sf::Vector2f impulse)
    {
        if (!isActive || mass <= 0.0f)
            return;
        velocity += impulse / mass;
    }

    void setPosition(sf::Vector2f pos)
    {
        position = pos;
        syncShapes();
    }

    void setVelocity(sf::Vector2f vel) { velocity = vel; }

    void setActive(bool active)
    {
        isActive = active;
        if (!isActive)
        {
            velocity = sf::Vector2f(0.0f, 0.0f);
        }
    }

    int getBallID() const { return ballID; }
    bool getIsCueBall() const { return isCueBall; }
    bool getIsActive() const { return isActive; }
    sf::Vector2f getPosition() const { return position; }
    sf::Vector2f getVelocity() const { return velocity; }
    float getRadius() const { return radius; }
    float getMass() const { return mass; }
    float getSpeed() const { return std::hypot(velocity.x, velocity.y); }
    bool isMoving() const { return (velocity.x != 0.0f || velocity.y != 0.0f); }

    void draw(sf::RenderWindow &window) const
    {
        if (!isActive)
            return;

        window.draw(shadowShape);
        window.draw(bodyShape);

        if (ballID >= 9 && ballID <= 15)
        {
            window.draw(stripeShape);
        }
        if (!isCueBall)
        {
            window.draw(badgeShape);
            if (hasFont)
            {
                window.draw(numberText);
            }
        }
        window.draw(highlightShape);
    }
};