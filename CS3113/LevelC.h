#ifndef LEVELC_H
#define LEVELC_H

#include "Level.h"

class LevelC : public Level
{
private:
    // 0 none, 1 room, 2 secret, 3 boss
    int mRooms[ROOMS_DOWN][ROOMS_ACROSS] = {
        { 0, 0, 0, 0 },
        { 1, 1, 3, 0 },
        { 0, 0, 0, 0 }
    };

    bool mTrueBoss = false;
    bool mCrackShown = false;
    float mSurviveTimer = 0.0f;
    int mSlimeCount = 0;

protected:
    void updateBoss(float deltaTime) override;

public:
    LevelC(Vector2 origin, const char *bgHexCode);

    void initialise() override;
};

#endif
