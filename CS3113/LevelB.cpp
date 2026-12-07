#include "LevelB.h"

LevelB::LevelB(Vector2 origin, const char *bgHexCode) : Level{ origin, bgHexCode } {}

void LevelB::initialise()
{
    setup(mRooms, "assets/BGM/Transmission.mp3", 0.8f, LEVEL_C);

    addPlayer(7, 4);
    addExit(49, 20);

    // room 2
    addEnemy(21, 4, TURRET);
    addEnemy(18, 2, CHASER);
    addEnemy(24, 6, CHASER);

    // room 3
    addEnemy(31, 2, TURRET);
    addEnemy(39, 6, TURRET);
    addEnemy(31, 6, PATROLLER);
    addEnemy(39, 2, CHASER);

    // room 4
    addEnemy(35, 12, CHASER);
    addEnemy(35, 10, TURRET);
    addEnemy(31, 12, PATROLLER);

    // room before the exit
    addEnemy(49, 12, CHASER);
    addEnemy(46, 11, TURRET);
    addEnemy(52, 13, TURRET);

    // secret room
    addBoss(21, 12, { 3, 7 }, 160.0f, 24);
    mBoss->setSpeed(130);
    mBossMessage = "Log 2: Don't shoot the green monster. Just dodge and wait.";
}

void LevelB::updateBoss(float deltaTime)
{
    mBossTimer -= deltaTime;
    if (mBossTimer > 0.0f) return;
    mBossTimer = 1.0f;
    fireRing(mBoss->getPosition(), 6, mBossAngle);
    mBossAngle += PI / 6.0f;
}
