#ifndef LEVELB_H
#define LEVELB_H

#include "Level.h"

class LevelB : public Level
{
private:
    // 0 none, 1 room, 2 secret, 3 boss
    int mRooms[ROOMS_DOWN][ROOMS_ACROSS] = {
        { 1, 1, 1, 0 },
        { 0, 2, 1, 1 },
        { 0, 0, 0, 1 }
    };

protected:
    void updateBoss(float deltaTime) override;

public:
    LevelB(Vector2 origin, const char *bgHexCode);

    void initialise() override;
};

#endif // LEVELB_H
