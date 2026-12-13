#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <algorithm>
#include "ArenaBoard.hpp"
#include "PoolBall.hpp"

struct TrajectoryPreview
{
    bool valid = false;
    sf::Vector2f startPos;
    sf::Vector2f ghostBallPos;

    bool hitBall = false;
    sf::Vector2f targetBallPos;
    sf::Vector2f targetBounceEnd;
    bool hasCueDeflection = false;
    sf::Vector2f cueDeflectionEnd;

    bool hitRail = false;
    sf::Vector2f railBounceEnd;
};

class PhysicsSolver
{
private:
    float ballRestitution;
    int subSteps;

public:
    PhysicsSolver(float restitution = 0.96f, int iterations = 6)
        : ballRestitution(restitution), subSteps(iterations) {}

    void resolveBallCollision(PoolBall &a, PoolBall &b) const
    {
        if (!a.getIsActive() || !b.getIsActive())
            return;

        sf::Vector2f delta = b.getPosition() - a.getPosition();
        float dist = std::hypot(delta.x, delta.y);
        float minDist = a.getRadius() + b.getRadius();

        if (dist >= minDist || dist <= 0.0001f)
            return;

        sf::Vector2f normal = delta / dist;

        float penetration = minDist - dist;
        float invMassA = (a.getMass() > 0.0f) ? (1.0f / a.getMass()) : 0.0f;
        float invMassB = (b.getMass() > 0.0f) ? (1.0f / b.getMass()) : 0.0f;
        float invMassSum = invMassA + invMassB;
        if (invMassSum <= 0.0f)
            return;

        sf::Vector2f correction = normal * (penetration / invMassSum);
        a.setPosition(a.getPosition() - correction * invMassA);
        b.setPosition(b.getPosition() + correction * invMassB);

        sf::Vector2f relVel = b.getVelocity() - a.getVelocity();
        float velAlongNormal = relVel.x * normal.x + relVel.y * normal.y;

        if (velAlongNormal > 0.0f)
            return;

        float impulseScalar = -(1.0f + ballRestitution) * velAlongNormal / invMassSum;
        sf::Vector2f impulse = normal * impulseScalar;

        a.setVelocity(a.getVelocity() - impulse * invMassA);
        b.setVelocity(b.getVelocity() + impulse * invMassB);
    }

    void resolveRailBounce(PoolBall &ball, const CushionRail &rail) const
    {
        if (!rail.checkOverlap(ball))
            return;

        sf::FloatRect bounds = rail.getBounds();
        sf::Vector2f pos = ball.getPosition();
        float r = ball.getRadius();

        float closestX = std::max(bounds.left, std::min(pos.x, bounds.left + bounds.width));
        float closestY = std::max(bounds.top, std::min(pos.y, bounds.top + bounds.height));

        sf::Vector2f delta(pos.x - closestX, pos.y - closestY);
        float dist = std::hypot(delta.x, delta.y);

        sf::Vector2f normal = rail.getNormal();
        if (dist > 0.0001f)
        {
            normal = delta / dist;
        }

        float penetration = r - dist;
        if (penetration > 0.0f)
        {
            pos += normal * penetration;
            ball.setPosition(pos);
        }

        sf::Vector2f vel = ball.getVelocity();
        float vn = vel.x * normal.x + vel.y * normal.y;
        if (vn < 0.0f)
        {
            float e = rail.getRestitution();
            vel -= normal * ((1.0f + e) * vn);
            ball.setVelocity(vel);
        }
    }

private:
    void clampInsidePlayArea(PoolBall &ball, const sf::FloatRect &area) const
    {
        if (!ball.getIsActive())
            return;

        sf::Vector2f pos = ball.getPosition();
        sf::Vector2f vel = ball.getVelocity();
        float r = ball.getRadius();
        bool corrected = false;

        if (pos.x - r < area.left)
        {
            pos.x = area.left + r;
            if (vel.x < 0.0f)
                vel.x = -vel.x * 0.85f;
            corrected = true;
        }
        else if (pos.x + r > area.left + area.width)
        {
            pos.x = area.left + area.width - r;
            if (vel.x > 0.0f)
                vel.x = -vel.x * 0.85f;
            corrected = true;
        }

        if (pos.y - r < area.top)
        {
            pos.y = area.top + r;
            if (vel.y < 0.0f)
                vel.y = -vel.y * 0.85f;
            corrected = true;
        }
        else if (pos.y + r > area.top + area.height)
        {
            pos.y = area.top + area.height - r;
            if (vel.y > 0.0f)
                vel.y = -vel.y * 0.85f;
            corrected = true;
        }

        if (corrected)
        {
            ball.setPosition(pos);
            ball.setVelocity(vel);
        }
    }

public:
    bool areAllBallsStopped(const std::vector<PoolBall> &balls) const
    {
        for (const auto &ball : balls)
        {
            if (ball.getIsActive() && ball.isMoving())
                return false;
        }
        return true;
    }

    void stepPhysics(std::vector<PoolBall> &balls, const ArenaBoard &board, float dt, float friction) const
    {
        if (dt <= 0.0f)
            return;

        float subDt = dt / static_cast<float>(subSteps);
        const auto &rails = board.getRails();
        sf::FloatRect playArea = board.getPlayArea();

        for (int step = 0; step < subSteps; ++step)
        {
            for (auto &ball : balls)
            {
                ball.update(subDt, friction);
            }

            board.checkPockets(balls);

            for (std::size_t i = 0; i < balls.size(); ++i)
            {
                if (!balls[i].getIsActive())
                    continue;
                for (std::size_t j = i + 1; j < balls.size(); ++j)
                {
                    if (!balls[j].getIsActive())
                        continue;
                    resolveBallCollision(balls[i], balls[j]);
                }
            }

            for (auto &ball : balls)
            {
                if (!ball.getIsActive())
                    continue;
                for (const auto &rail : rails)
                {
                    resolveRailBounce(ball, rail);
                }
                clampInsidePlayArea(ball, playArea);
            }
        }
    }

    TrajectoryPreview predictTrajectory(
        const PoolBall &cueBall,
        const std::vector<PoolBall> &balls,
        const ArenaBoard &board,
        sf::Vector2f aimDir) const
    {
        TrajectoryPreview preview;
        float dirLen = std::hypot(aimDir.x, aimDir.y);
        if (!cueBall.getIsActive() || dirLen < 0.0001f)
            return preview;

        sf::Vector2f dir = aimDir / dirLen;
        sf::Vector2f origin = cueBall.getPosition();
        float cueR = cueBall.getRadius();
        sf::FloatRect area = board.getPlayArea();

        float tWall = 1e9f;
        sf::Vector2f wallNormal(0.0f, 0.0f);

        if (dir.x < -0.0001f)
        {
            float t = (area.left + cueR - origin.x) / dir.x;
            if (t >= 0.0f && t < tWall)
            {
                tWall = t;
                wallNormal = sf::Vector2f(1.0f, 0.0f);
            }
        }
        else if (dir.x > 0.0001f)
        {
            float t = (area.left + area.width - cueR - origin.x) / dir.x;
            if (t >= 0.0f && t < tWall)
            {
                tWall = t;
                wallNormal = sf::Vector2f(-1.0f, 0.0f);
            }
        }

        if (dir.y < -0.0001f)
        {
            float t = (area.top + cueR - origin.y) / dir.y;
            if (t >= 0.0f && t < tWall)
            {
                tWall = t;
                wallNormal = sf::Vector2f(0.0f, 1.0f);
            }
        }
        else if (dir.y > 0.0001f)
        {
            float t = (area.top + area.height - cueR - origin.y) / dir.y;
            if (t >= 0.0f && t < tWall)
            {
                tWall = t;
                wallNormal = sf::Vector2f(0.0f, -1.0f);
            }
        }

        float tMinBall = tWall;
        const PoolBall *hitTarget = nullptr;

        for (const auto &target : balls)
        {
            if (!target.getIsActive() || target.getIsCueBall())
                continue;

            sf::Vector2f toTarget = target.getPosition() - origin;
            float proj = toTarget.x * dir.x + toTarget.y * dir.y;
            if (proj <= 0.0f)
                continue;

            float perpSq = (toTarget.x * toTarget.x + toTarget.y * toTarget.y) - (proj * proj);
            float sumR = cueR + target.getRadius();
            float sumRSq = sumR * sumR;

            if (perpSq >= sumRSq)
                continue;

            float thc = std::sqrt(sumRSq - perpSq);
            float tHit = proj - thc;

            if (tHit >= 0.0f && tHit < tMinBall)
            {
                tMinBall = tHit;
                hitTarget = &target;
            }
        }

        preview.valid = true;
        preview.startPos = origin;

        if (hitTarget != nullptr)
        {
            preview.ghostBallPos = origin + dir * tMinBall;
            preview.hitBall = true;
            preview.targetBallPos = hitTarget->getPosition();

            sf::Vector2f impactNormal = preview.targetBallPos - preview.ghostBallPos;
            float nLen = std::hypot(impactNormal.x, impactNormal.y);
            if (nLen > 0.0001f)
            {
                impactNormal /= nLen;
                preview.targetBounceEnd = preview.targetBallPos + impactNormal * 95.0f;

                float dot = dir.x * impactNormal.x + dir.y * impactNormal.y;
                sf::Vector2f tangent = dir - impactNormal * dot;
                float tLen = std::hypot(tangent.x, tangent.y);
                if (tLen > 0.08f)
                {
                    tangent /= tLen;
                    preview.hasCueDeflection = true;
                    preview.cueDeflectionEnd = preview.ghostBallPos + tangent * 65.0f;
                }
            }
        }
        else
        {
            preview.ghostBallPos = origin + dir * tWall;
            preview.hitRail = true;

            float dot = dir.x * wallNormal.x + dir.y * wallNormal.y;
            sf::Vector2f reflectDir = dir - wallNormal * (2.0f * dot);
            preview.railBounceEnd = preview.ghostBallPos + reflectDir * 85.0f;
        }

        return preview;
    }
};