#include "LevelA.h"

LevelA::LevelA(Vector2 origin, const char *bgHexCode) : Level{ origin, bgHexCode } {}

void LevelA::initialise()
{
    setup(mRooms, "assets/BGM/Sector.mp3", 0.4f, LEVEL_B);

    addPlayer(7, 12);
    addExit(35, 4);

    // room right of the start
    addEnemy(18, 10, PATROLLER);
    addEnemy(24, 14, PATROLLER);
    addEnemy(24, 10, CHASER);

    // room above that
    addEnemy(17, 2, CHASER);
    addEnemy(25, 6, CHASER);
    addEnemy(17, 6, PATROLLER);

    // room before the exit
    addEnemy(35, 10, PATROLLER);
    addEnemy(35, 14, CHASER);
    addEnemy(31, 12, PATROLLER);

    // secret room
    addBoss(21, 20, { 2, 6 }, 160.0f, 20);
    mBoss->setSpeed(110);
    mBossMessage = "Log 1: Something is hiding inside the big green monster.";
}

void LevelA::updateBoss(float deltaTime)
{
    mBossTimer -= deltaTime;
    if (mBossTimer > 0.0f) return;
    mBossTimer = 1.2f;
    fireRing(mBoss->getPosition(), 4, mBossAngle);
    mBossAngle += PI / 4.0f;
}
