#include <cassert>
#include <cmath>
#include "../include/PoolEngine.hpp"

static void verifyRules()
{
    AimingSystem aim;
    PoolBall testCue(0, true, {300.0f, 300.0f});
    aim.updateAim({400.0f, 300.0f}, testCue.getPosition());
    assert(std::fabs(aim.getAimDirection().x - 1.0f) < 0.001f);
    assert(!aim.executeStrike(testCue));
    aim.startCharge({400.0f, 300.0f});
    aim.updateCharge({320.0f, 300.0f});
    assert(aim.getIsCharging() && aim.getPowerLevel() > 0.0f);
    assert(aim.executeStrike(testCue) && testCue.isMoving() && !aim.getIsCharging());
    assert(!aim.executeStrike(testCue, {1.0f, 0.0f}, 0.5f));

    PhysicsSolver solver;
    PoolBall colA(0, true, {200.0f, 300.0f}, 12.0f);
    PoolBall colB(1, false, {220.0f, 300.0f}, 12.0f);
    colA.setVelocity({200.0f, 0.0f});
    solver.resolveBallCollision(colA, colB);
    assert(colB.getPosition().x - colA.getPosition().x >= 23.99f);
    assert(colB.getVelocity().x > 150.0f);

    CushionRail topRail(sf::FloatRect(140.0f, 142.0f, 720.0f, 18.0f), sf::Vector2f(0.0f, 1.0f));
    PoolBall wallBall(2, false, {300.0f, 168.0f}, 12.0f);
    wallBall.setVelocity({0.0f, -150.0f});
    solver.resolveRailBounce(wallBall, topRail);
    assert(wallBall.getVelocity().y > 0.0f);

    ScoreHUD hud;
    PocketSensor pocket({100.0f, 100.0f}, 22.0f);
    pocket.addObserver([&](int id, bool isCue) { hud.onBallPocketed(id, isCue); });

    PoolBall b1(1, false, {105.0f, 100.0f});
    PoolBall b2(2, false, {100.0f, 105.0f});
    PoolBall cue(0, true, {100.0f, 100.0f});

    hud.incrementShot();
    assert(pocket.checkAndNotify(b1) && hud.getScore() == 100 && hud.getComboCount() == 1 && hud.getPopupTimer() > 1.7f);
    assert(pocket.checkAndNotify(b2) && hud.getScore() == 300 && hud.getComboCount() == 2 && hud.getMaxCombo() == 2);
    hud.recordSuccessfulShot();

    hud.incrementShot();
    assert(pocket.checkAndNotify(cue) && hud.getComboCount() == 0 && hud.getPocketedCount() == 2 && hud.getAccuracy() == 50);

    hud.updateHUD(1.0f);
    assert(hud.getPopupTimer() > 0.0f);
    hud.updateHUD(1.0f);
    assert(hud.getPopupTimer() == 0.0f);

    ArenaBoard board;
    std::vector<PoolBall> testBalls;
    testBalls.emplace_back(1, false, sf::Vector2f(500.0f, 340.0f), 12.0f);
    assert(!board.isPositionValid({510.0f, 340.0f}, testBalls, 12.0f));
    assert(!board.isPositionValid({145.0f, 340.0f}, testBalls, 12.0f));
    assert(!board.isPositionValid({156.0f, 176.0f}, testBalls, 12.0f));
    assert(board.isPositionValid({400.0f, 340.0f}, testBalls, 12.0f));

    PoolEngine engine(false);
    assert(engine.getState() == GameState::BALL_IN_HAND);
    assert(!engine.strikeCueBall({1.0f, 0.0f}, 0.5f));
    assert(!engine.placeCueBall({145.0f, 340.0f}) && engine.getState() == GameState::BALL_IN_HAND);
    assert(engine.placeCueBall({320.0f, 340.0f}) && engine.getState() == GameState::AIMING);
    assert(!engine.placeCueBall({400.0f, 340.0f}));
    assert(!engine.strikeCueBall({1.0f, 0.0f}, 0.0f));

    auto &balls = engine.getBalls();
    balls[1].setPosition({155.0f, 175.0f});
    assert(engine.strikeCueBall({-1.0f, -1.0f}, 0.55f));
    assert(engine.getState() == GameState::SIMULATING);
    assert(!engine.strikeCueBall({1.0f, 0.0f}, 0.5f));

    for (int i = 0; i < 240 && engine.getState() == GameState::SIMULATING; ++i)
        engine.update(0.05f);

    assert(engine.getState() == GameState::BALL_IN_HAND);
    assert(engine.getHUD().getComboCount() == 0);
    assert(engine.getHUD().getAccuracy() == 0);
    assert(engine.getHUD().getPopupTimer() > 1.7f);

    assert(!engine.placeCueBall({145.0f, 340.0f}) && engine.getState() == GameState::BALL_IN_HAND);
    assert(!engine.placeCueBall({156.0f, 176.0f}) && engine.getState() == GameState::BALL_IN_HAND);
    assert(engine.placeCueBall({220.0f, 160.0f + 25.0f}) && engine.getState() == GameState::AIMING);
    assert(balls[0].getIsActive() && !balls[0].isMoving());

    for (std::size_t i = 2; i < balls.size(); ++i)
        balls[i].setActive(false);
    balls[1].setActive(true);
    balls[1].setPosition({162.0f, 182.0f});
    balls[0].setPosition({205.0f, 225.0f});

    assert(engine.strikeCueBall({-1.0f, -1.0f}, 0.35f));
    for (int i = 0; i < 240 && engine.getState() == GameState::SIMULATING; ++i)
        engine.update(0.05f);

    assert(engine.getState() == GameState::VICTORY);
    assert(engine.getHUD().getComboCount() == 1);

    engine.setupRackFormation();
    assert(engine.getState() == GameState::BALL_IN_HAND && !balls[0].getIsActive() && engine.getHUD().getScore() == 0);
}

int main()
{
    verifyRules();
    PoolEngine engine;
    engine.run();
    return 0;
}
