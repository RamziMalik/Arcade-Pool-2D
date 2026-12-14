#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "AimingSystem.hpp"
#include "ArenaBoard.hpp"
#include "PhysicsSolver.hpp"
#include "PoolBall.hpp"
#include "ScoreHUD.hpp"

enum class GameState
{
    BALL_IN_HAND,
    AIMING,
    SIMULATING,
    VICTORY
};

class PoolEngine
{
private:
    sf::RenderWindow window;
    GameState state;
    ArenaBoard board;
    AimingSystem aimSystem;
    PhysicsSolver physicsSolver;
    ScoreHUD hud;
    std::vector<PoolBall> balls;
    sf::Clock frameClock;
    float tableFriction;
    sf::Vector2f currentMousePos;

    bool targetPocketedThisTurn;
    bool foulThisTurn;

    const char *getStateLabel() const
    {
        switch (state)
        {
        case GameState::BALL_IN_HAND: return foulThisTurn ? "FOUL! BALL-IN-HAND" : "BALL-IN-HAND";
        case GameState::AIMING:       return "AIMING";
        case GameState::SIMULATING:   return "SIMULATING";
        case GameState::VICTORY:      return "VICTORY";
        }
        return "";
    }

    PoolBall *getCueBall()
    {
        for (auto &ball : balls)
        {
            if (ball.getIsCueBall())
                return &ball;
        }
        return nullptr;
    }

    const PoolBall *getCueBall() const
    {
        for (const auto &ball : balls)
        {
            if (ball.getIsCueBall())
                return &ball;
        }
        return nullptr;
    }

    bool areAllTargetsPocketed() const
    {
        for (const auto &ball : balls)
        {
            if (!ball.getIsCueBall() && ball.getIsActive())
                return false;
        }
        return true;
    }

    void updateHoverAim()
    {
        const PoolBall *cue = getCueBall();
        if (!cue || !cue->getIsActive())
            return;

        aimSystem.updateAim(currentMousePos, cue->getPosition());
    }

    bool executeSlingshotLaunch()
    {
        PoolBall *cue = getCueBall();
        if (state != GameState::AIMING || !cue || !physicsSolver.areAllBallsStopped(balls))
            return false;

        if (!aimSystem.executeStrike(*cue))
            return false;

        targetPocketedThisTurn = false;
        foulThisTurn = false;
        hud.incrementShot();
        state = GameState::SIMULATING;
        return true;
    }

    void renderBallInHandPreview()
    {
        if (state != GameState::BALL_IN_HAND)
            return;

        const PoolBall *cue = getCueBall();
        float r = cue ? cue->getRadius() : 12.0f;
        bool valid = board.isPositionValid(currentMousePos, balls, r);

        sf::CircleShape previewBall(r);
        previewBall.setOrigin(r, r);
        previewBall.setPosition(currentMousePos);
        previewBall.setFillColor(sf::Color(245, 245, 245, 130));
        window.draw(previewBall);

        sf::CircleShape ring(r + 4.0f);
        ring.setOrigin(r + 4.0f, r + 4.0f);
        ring.setPosition(currentMousePos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.2f);
        ring.setOutlineColor(valid ? sf::Color(60, 235, 100, 235) : sf::Color(245, 65, 65, 235));
        window.draw(ring);
    }

public:
    explicit PoolEngine(bool openWindow = true)
        : state(GameState::BALL_IN_HAND),
          physicsSolver(0.96f, 6),
          tableFriction(0.75f),
          currentMousePos(0.0f, 0.0f),
          targetPocketedThisTurn(false),
          foulThisTurn(false)
    {
        if (openWindow)
        {
            window.create(sf::VideoMode(1000, 650),
                          "Arcade Pool 2D",
                          sf::Style::Titlebar | sf::Style::Close);
            window.setFramerateLimit(60);
        }
        initGame();
    }

    GameState getState() const { return state; }
    const ScoreHUD &getHUD() const { return hud; }
    const AimingSystem &getAimSystem() const { return aimSystem; }
    std::vector<PoolBall> &getBalls() { return balls; }
    const std::vector<PoolBall> &getBalls() const { return balls; }

    void onFoulTriggered()
    {
        foulThisTurn = true;
    }

    bool strikeCueBall(sf::Vector2f direction, float powerRatio)
    {
        PoolBall *cue = getCueBall();
        if (state != GameState::AIMING || !cue || !physicsSolver.areAllBallsStopped(balls))
            return false;

        if (!aimSystem.executeStrike(*cue, direction, powerRatio))
            return false;

        targetPocketedThisTurn = false;
        foulThisTurn = false;
        hud.incrementShot();
        state = GameState::SIMULATING;
        return true;
    }

    bool placeCueBall(sf::Vector2f mousePos)
    {
        PoolBall *cue = getCueBall();
        if (state != GameState::BALL_IN_HAND || !cue)
            return false;
        if (!board.isPositionValid(mousePos, balls, cue->getRadius()))
            return false;

        cue->setPosition(mousePos);
        cue->setVelocity(sf::Vector2f(0.0f, 0.0f));
        cue->setActive(true);
        aimSystem.cancelCharge();
        foulThisTurn = false;
        hud.clearPopup();

        sf::Vector2f defaultTarget(board.getFootSpotX(), board.getCenterY());
        for (const auto &b : balls)
        {
            if (!b.getIsCueBall() && b.getIsActive())
            {
                defaultTarget = b.getPosition();
                break;
            }
        }
        aimSystem.setAimDirection(defaultTarget - mousePos);

        state = GameState::AIMING;
        return true;
    }

    void setupRackFormation()
    {
        balls.clear();
        const float ballRadius = 12.0f;

        sf::Vector2f cuePos(board.getHeadStringX(), board.getCenterY());
        balls.emplace_back(0, true, cuePos, ballRadius);
        balls.back().setActive(false);

        const int rackOrder[15] = {
            1,
            9, 2,
            3, 8, 10,
            11, 4, 12, 5,
            6, 13, 14, 7, 15};

        float startX = board.getFootSpotX();
        float startY = board.getCenterY();
        float gap = 0.6f;
        float rowSpacing = (2.0f * ballRadius) + gap;
        float colSpacing = rowSpacing * 0.8660254f;

        int index = 0;
        for (int col = 0; col < 5; ++col)
        {
            float x = startX + col * colSpacing;
            for (int row = 0; row <= col; ++row)
            {
                float y = startY + (row - col * 0.5f) * rowSpacing;
                balls.emplace_back(rackOrder[index++], false, sf::Vector2f(x, y), ballRadius);
            }
        }

        currentMousePos = cuePos;
        if (window.isOpen())
        {
            sf::Vector2i mp = sf::Mouse::getPosition(window);
            currentMousePos = sf::Vector2f(static_cast<float>(mp.x), static_cast<float>(mp.y));
        }
        aimSystem.reset(currentMousePos);
        targetPocketedThisTurn = false;
        foulThisTurn = false;
        hud.reset();
        state = GameState::BALL_IN_HAND;
    }

    void initGame()
    {
        board.setupBoard();
        board.addPocketObserver([this](int ballID, bool isCue) { hud.onBallPocketed(ballID, isCue); });
        board.addPocketObserver([this](int, bool isCue) {
            if (isCue) onFoulTriggered();
            else targetPocketedThisTurn = true;
        });
        setupRackFormation();
    }

    void handleEvents()
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }

            if (event.type == sf::Event::MouseMoved)
            {
                currentMousePos = sf::Vector2f(static_cast<float>(event.mouseMove.x),
                                               static_cast<float>(event.mouseMove.y));
            }

            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Escape)
                {
                    window.close();
                }
                else if (event.key.code == sf::Keyboard::R)
                {
                    setupRackFormation();
                }
                else if (event.key.code == sf::Keyboard::Space && state == GameState::AIMING)
                {
                    strikeCueBall(aimSystem.getAimDirection(), 0.6f);
                }
            }

            if (state == GameState::BALL_IN_HAND)
            {
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
                {
                    currentMousePos = sf::Vector2f(static_cast<float>(event.mouseButton.x),
                                                   static_cast<float>(event.mouseButton.y));
                    placeCueBall(currentMousePos);
                }
            }
            else if (state == GameState::AIMING)
            {
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
                {
                    PoolBall *cue = getCueBall();
                    if (cue && cue->getIsActive() && physicsSolver.areAllBallsStopped(balls))
                    {
                        sf::Vector2f clickPos(static_cast<float>(event.mouseButton.x),
                                              static_cast<float>(event.mouseButton.y));
                        currentMousePos = clickPos;
                        updateHoverAim();
                        aimSystem.startCharge(clickPos);
                    }
                }
                else if (event.type == sf::Event::MouseMoved)
                {
                    if (aimSystem.getIsCharging())
                        aimSystem.updateCharge(currentMousePos);
                    else
                        updateHoverAim();
                }
                else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left)
                {
                    if (aimSystem.getIsCharging())
                    {
                        currentMousePos = sf::Vector2f(static_cast<float>(event.mouseButton.x),
                                                       static_cast<float>(event.mouseButton.y));
                        aimSystem.updateCharge(currentMousePos);

                        if (aimSystem.getPowerLevel() > 0.0f)
                        {
                            executeSlingshotLaunch();
                        }
                        else
                        {
                            aimSystem.cancelCharge();
                            updateHoverAim();
                        }
                    }
                }
                else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Right)
                {
                    if (aimSystem.getIsCharging())
                    {
                        aimSystem.cancelCharge();
                        updateHoverAim();
                    }
                }
            }
        }
    }

    void update(float dt)
    {
        hud.updateHUD(dt);

        if (state == GameState::SIMULATING)
        {
            physicsSolver.stepPhysics(balls, board, dt, tableFriction);

            if (physicsSolver.areAllBallsStopped(balls))
            {
                if (foulThisTurn)
                {
                    hud.resetCombo();
                    if (areAllTargetsPocketed())
                    {
                        state = GameState::VICTORY;
                    }
                    else
                    {
                        if (window.isOpen())
                        {
                            sf::Vector2i mp = sf::Mouse::getPosition(window);
                            currentMousePos = sf::Vector2f(static_cast<float>(mp.x), static_cast<float>(mp.y));
                        }
                        hud.onBallInHandStarted();
                        state = GameState::BALL_IN_HAND;
                    }
                }
                else
                {
                    if (targetPocketedThisTurn)
                    {
                        hud.recordSuccessfulShot();
                    }
                    else
                    {
                        hud.resetCombo();
                    }

                    if (areAllTargetsPocketed())
                    {
                        state = GameState::VICTORY;
                    }
                    else
                    {
                        if (window.isOpen())
                        {
                            sf::Vector2i mp = sf::Mouse::getPosition(window);
                            currentMousePos = sf::Vector2f(static_cast<float>(mp.x), static_cast<float>(mp.y));
                        }
                        state = GameState::AIMING;
                        updateHoverAim();
                    }
                }
            }
        }
    }

    void render()
    {
        window.clear(sf::Color(22, 28, 38));

        board.renderBoard(window);

        for (const auto &ball : balls)
        {
            ball.draw(window);
        }

        if (state == GameState::AIMING)
        {
            const PoolBall *cue = getCueBall();
            if (cue && cue->getIsActive())
            {
                aimSystem.draw(window, *cue, balls, board, physicsSolver);
            }
        }

        renderBallInHandPreview();
        hud.renderHUD(window, aimSystem.getPowerLevel(),
                      aimSystem.getIsCharging() && state == GameState::AIMING,
                      getStateLabel());

        if (state == GameState::VICTORY)
        {
            hud.renderVictoryOverlay(window);
        }

        window.display();
    }

    void run()
    {
        while (window.isOpen())
        {
            float dt = std::min(frameClock.restart().asSeconds(), 0.05f);
            handleEvents();
            update(dt);
            render();
        }
    }
};
