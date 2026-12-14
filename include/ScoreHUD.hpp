#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "PoolBall.hpp"

class ScoreHUD {
private:
    int score = 0;
    int shotsTaken = 0;
    int successfulShots = 0;
    int comboCount = 0;
    int maxCombo = 0;
    int pocketedCount = 0;
    std::array<bool, 16> ballPocketed{};
    std::vector<PoolBall> trayBalls;

    sf::Text statusText;
    sf::Color popupColor = sf::Color::White;
    float popupTimer = 0.0f;
    static constexpr float POPUP_DURATION = 1.8f;

    sf::RectangleShape powerBar;
    bool hasFont = false;
    const sf::Font* font = nullptr;

    void drawPanel(sf::RenderWindow& win, float x, float y, float w, float h,
                   sf::Color outlineColor = sf::Color(78, 96, 118)) const {
        sf::RectangleShape box(sf::Vector2f(w, h));
        box.setPosition(x, y);
        box.setFillColor(sf::Color(16, 22, 32, 235));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(outlineColor);
        win.draw(box);
    }

    void drawText(sf::RenderWindow& win, const std::string& str, unsigned int size,
                  sf::Color color, sf::Vector2f pos, int align = 0, bool bold = true) const {
        if (!hasFont) return;
        sf::Text txt(str, *font, size);
        txt.setFillColor(color);
        if (bold) txt.setStyle(sf::Text::Bold);
        sf::FloatRect b = txt.getLocalBounds();
        float ox = (align == 1) ? (b.left + b.width * 0.5f) : (align == 2 ? (b.left + b.width) : b.left);
        txt.setOrigin(ox, b.top + b.height * 0.5f);
        txt.setPosition(pos);
        win.draw(txt);
    }

    void showPopup(const std::string& msg, sf::Color color) {
        popupColor = color;
        popupTimer = POPUP_DURATION;
        if (!hasFont) return;

        statusText.setFont(*font);
        statusText.setString(msg);
        statusText.setCharacterSize(22);
        statusText.setStyle(sf::Text::Bold);
        statusText.setFillColor(color);
        statusText.setOutlineThickness(1.5f);
        statusText.setOutlineColor(sf::Color(10, 14, 20, 220));

        sf::FloatRect b = statusText.getLocalBounds();
        statusText.setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
        statusText.setPosition(500.0f, 200.0f);
    }

public:
    ScoreHUD() {
        font = &PoolBall::getSharedFont(hasFont);
        ballPocketed.fill(false);
        powerBar.setPosition(370.0f, 60.0f);
        powerBar.setSize(sf::Vector2f(260.0f, 16.0f));

        trayBalls.reserve(15);
        for (int id = 1; id <= 15; ++id) {
            trayBalls.emplace_back(id, false, sf::Vector2f(120.0f + (id - 1) * 23.5f, 599.0f), 9.5f);
        }
    }

    static sf::Color powerColor(float ratio) {
        float r = std::max(0.0f, std::min(1.0f, ratio));
        if (r < 0.5f) {
            float t = r * 2.0f;
            return sf::Color(static_cast<sf::Uint8>(50 + t * 200), 215, static_cast<sf::Uint8>(75 - t * 45));
        }
        float t = (r - 0.5f) * 2.0f;
        return sf::Color(250, static_cast<sf::Uint8>(215 - t * 165), 30);
    }

    void onBallPocketed(int ballID, bool isCueBall) {
        if (isCueBall) {
            resetCombo();
            showPopup("FOUL! Ball-in-Hand", sf::Color(255, 75, 75));
            return;
        }
        if (ballID >= 1 && ballID <= 15 && !ballPocketed[ballID]) {
            ballPocketed[ballID] = true;
            pocketedCount++;
        }
        comboCount++;
        if (comboCount > maxCombo) maxCombo = comboCount;

        int pts = 100 * comboCount;
        score += pts;

        if (comboCount >= 2) {
            showPopup("COMBO x" + std::to_string(comboCount) + "! +" + std::to_string(pts),
                      sf::Color(255, 220, 60));
        } else {
            showPopup("+" + std::to_string(pts), sf::Color(255, 245, 200));
        }
    }

    void incrementShot() { shotsTaken++; }
    void recordSuccessfulShot() { successfulShots++; }
    void resetCombo() { comboCount = 0; }
    void clearPopup() { popupTimer = 0.0f; }

    void onBallInHandStarted() {
        resetCombo();
        showPopup("FOUL! Ball-in-Hand", sf::Color(255, 75, 75));
    }

    void updateHUD(float dt) {
        if (popupTimer <= 0.0f) return;
        popupTimer = std::max(0.0f, popupTimer - dt);

        if (hasFont) {
            sf::Uint8 alpha = static_cast<sf::Uint8>(255.0f * (popupTimer / POPUP_DURATION));
            statusText.setFillColor(sf::Color(popupColor.r, popupColor.g, popupColor.b, alpha));
            statusText.setOutlineColor(sf::Color(10, 14, 20, static_cast<sf::Uint8>(alpha * 0.85f)));
        }
    }

    void reset() {
        score = shotsTaken = successfulShots = comboCount = maxCombo = pocketedCount = 0;
        ballPocketed.fill(false);
        popupTimer = 0.0f;
    }

    int getScore() const { return score; }
    int getShotsTaken() const { return shotsTaken; }
    int getComboCount() const { return comboCount; }
    int getMaxCombo() const { return maxCombo; }
    int getPocketedCount() const { return pocketedCount; }
    int getAccuracy() const { return (shotsTaken > 0) ? (successfulShots * 100 / shotsTaken) : 0; }
    float getPopupTimer() const { return popupTimer; }

    void renderHUD(sf::RenderWindow& window, float powerRatio, bool isCharging, const std::string& stateLabel) const {
        bool isFoulBallInHand = (stateLabel.find("FOUL") != std::string::npos);
        bool isBallInHand = (stateLabel.find("BALL-IN-HAND") != std::string::npos ||
                             stateLabel.find("BALL IN HAND") != std::string::npos);
        bool isVictory = (stateLabel == "VICTORY");

        sf::Color stateOutline = isFoulBallInHand ? sf::Color(235, 75, 75)
                               : (isBallInHand ? sf::Color(80, 190, 240)
                               : (isVictory ? sf::Color(245, 200, 60) : sf::Color(78, 96, 118)));
        sf::Color stateTextCol = isFoulBallInHand ? sf::Color(255, 105, 105)
                               : (isBallInHand ? sf::Color(120, 215, 255)
                               : (isVictory ? sf::Color(255, 215, 65) : sf::Color(235, 240, 246)));

        drawPanel(window, 98.0f, 10.0f, 240.0f, 42.0f);
        drawPanel(window, 350.0f, 10.0f, 300.0f, 42.0f, stateOutline);
        drawPanel(window, 662.0f, 10.0f, 240.0f, 42.0f);

        drawText(window, "SKOR: " + std::to_string(score), 19, sf::Color(242, 246, 250), {116.0f, 31.0f}, 0);
        drawText(window, stateLabel, 15, stateTextCol, {500.0f, 31.0f}, 1);
        drawText(window, "KOMBO: x" + std::to_string(comboCount), 16,
                 comboCount >= 2 ? sf::Color(255, 215, 65) : sf::Color(175, 188, 205), {676.0f, 31.0f}, 0);

        for (int i = 0; i < 5; ++i) {
            sf::RectangleShape bar(sf::Vector2f(14.0f, 6.0f));
            bar.setPosition(804.0f + i * 17.0f, 28.0f);
            bar.setFillColor(i < comboCount ? sf::Color(250, 195, 45) : sf::Color(50, 62, 78));
            window.draw(bar);
        }

        sf::RectangleShape barBg(powerBar.getSize());
        barBg.setPosition(powerBar.getPosition());
        barBg.setFillColor(sf::Color(12, 18, 26));
        barBg.setOutlineThickness(1.5f);
        barBg.setOutlineColor(sf::Color(145, 160, 178));
        window.draw(barBg);

        float clamped = isCharging ? std::max(0.0f, std::min(1.0f, powerRatio)) : 0.0f;
        if (clamped > 0.0f) {
            sf::Color pCol = powerColor(clamped);
            sf::RectangleShape fill(sf::Vector2f((powerBar.getSize().x - 4.0f) * clamped,
                                                 powerBar.getSize().y - 4.0f));
            fill.setPosition(powerBar.getPosition().x + 2.0f, powerBar.getPosition().y + 2.0f);
            fill.setFillColor(pCol);
            window.draw(fill);

            drawText(window, std::to_string(static_cast<int>(clamped * 100.0f)) + "%",
                     14, pCol, {powerBar.getPosition().x + powerBar.getSize().x + 10.0f, 68.0f}, 0);
        }

        for (int i = 1; i <= 3; ++i) {
            sf::RectangleShape tick(sf::Vector2f(1.5f, powerBar.getSize().y));
            tick.setPosition(powerBar.getPosition().x + (powerBar.getSize().x * 0.25f) * i,
                             powerBar.getPosition().y);
            tick.setFillColor(sf::Color(145, 160, 178, 170));
            window.draw(tick);
        }

        drawPanel(window, 98.0f, 576.0f, 804.0f, 46.0f);
        for (int id = 1; id <= 15; ++id) {
            const PoolBall& tb = trayBalls[id - 1];
            tb.draw(window);
            if (ballPocketed[id]) {
                sf::CircleShape dim(tb.getRadius() + 1.5f);
                dim.setOrigin(dim.getRadius(), dim.getRadius());
                dim.setPosition(tb.getPosition());
                dim.setFillColor(sf::Color(16, 22, 32, 185));
                window.draw(dim);
            }
        }

        std::string stats = "MASUK: " + std::to_string(pocketedCount) + "/15  |  PUKULAN: " +
                            std::to_string(shotsTaken) + "  |  MAX KOMBO: x" + std::to_string(maxCombo);
        drawText(window, stats, 13, sf::Color(225, 232, 242), {888.0f, 599.0f}, 2);

        const char* hint = isBallInHand
            ? "Klik Kiri di Area Meja Valid: Letakkan Bola Putih  |  R: Reset  |  ESC: Keluar"
            : "Gerak Mouse: Bidik  |  Klik & Tarik Kiri: Kunci & Tenaga  |  Klik Kanan: Batal  |  R: Reset  |  ESC: Keluar";
        drawText(window, hint, 11, sf::Color(130, 142, 160), {500.0f, 636.0f}, 1, false);

        if (popupTimer > 0.0f && hasFont) {
            window.draw(statusText);
        }
    }

    void renderVictoryOverlay(sf::RenderWindow& window) const {
        sf::RectangleShape overlay(sf::Vector2f(420.0f, 224.0f));
        overlay.setPosition(290.0f, 228.0f);
        overlay.setFillColor(sf::Color(12, 18, 28, 228));
        overlay.setOutlineThickness(2.0f);
        overlay.setOutlineColor(sf::Color(245, 200, 60, 220));
        window.draw(overlay);

        drawText(window, "VICTORY!", 32, sf::Color(255, 215, 65), {500.0f, 260.0f}, 1);
        drawText(window, "Skor Akhir: " + std::to_string(score), 16, sf::Color(240, 245, 250), {500.0f, 305.0f}, 1);
        drawText(window, "Total Pukulan: " + std::to_string(shotsTaken), 16, sf::Color(220, 230, 242), {500.0f, 331.0f}, 1);
        drawText(window, "Max Kombo: x" + std::to_string(maxCombo), 16, sf::Color(220, 230, 242), {500.0f, 357.0f}, 1);
        drawText(window, "Akurasi: " + std::to_string(getAccuracy()) + "%", 16, sf::Color(110, 235, 145), {500.0f, 383.0f}, 1);
        drawText(window, "Tekan R untuk Bermain Lagi | ESC untuk Keluar", 13, sf::Color(165, 178, 196), {500.0f, 424.0f}, 1, false);
    }
};