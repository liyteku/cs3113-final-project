#include "LevelC.h"

LevelC::LevelC(Vector2 origin, const char *bgHexCode) : Level{ origin, bgHexCode } {}

void LevelC::initialise()
{
    setup(mRooms, "assets/BGM/Pulse.mp3", 1.0f, WIN);
    mTrueBoss = false;
    mCrackShown = false;
    mSurviveTimer = 0.0f;
    mSlimeCount = 0;

    addPlayer(7, 12);
    addExit(35, 10);

    // before the boss
    addEnemy(21, 12, TURRET);

    // boss room
    addBoss(35, 12, { 0, 4 }, 192.0f, 30);
    mBossMessage = "The monster is dead. Go to the exit.";
}

void LevelC::updateBoss(float deltaTime)
{
    // spins while it fights
    mBoss->setAngle(mBoss->getAngle() + 60.0f * deltaTime);

    // true ending
    if (!mTrueBoss) {
        if (mBossHurt) {
            mBossHurt = false;
            mSurviveTimer = 0.0f;
            mCrackShown = false;
        }

        mSurviveTimer += deltaTime;

        if (mSurviveTimer > 10.0f && !mCrackShown) {
            mCrackShown = true;
            showMessage("The shell is cracking.");
        }

        if (mSurviveTimer >= 20.0f) {
            // the shell breaks, the purple source comes out
            Vector2 position = mBoss->getPosition();
            mBoss->deactivate();
            showExplosion(position);
            addBoss(35, 12, { 1, 5 }, 256.0f, 25);
            mBoss->setPosition(position);
            mBoss->setSpeed(60);
            mBoss->setAIState(FOLLOWING);
            mTrueBoss = true;
            mNextScene = GOOD_END;
            mBossMessage = "You killed it. Go to the exit.";
            showMessage("The shell broke. Something came out!");
            return;
        }
    }

    mBossTimer -= deltaTime;
    if (mBossTimer > 0.0f) return;

    if (mTrueBoss) {
        // purple source
        mBossTimer = 1.6f;
        fireRing(mBoss->getPosition(), 8, mBossAngle);
        mBossAngle += PI / 8.0f;
        // 5 slimes in total
        if (mSlimeCount < 5) {
            spawnEnemy(mBoss->getPosition(), PATROLLER, SLIME_SPRITE, 100, 2);
            mSlimeCount++;
        }
    }
    else {
        mBossTimer = 0.9f;
        fireRing(mBoss->getPosition(), 8, mBossAngle);
        mBossAngle += PI / 10.0f;
    }
}
