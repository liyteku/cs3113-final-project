#ifndef LEVELA_H
#define LEVELA_H

#include "Level.h"

class LevelA : public Level
{
private:
    // 0 none, 1 room, 2 secret, 3 boss
    int mRooms[ROOMS_DOWN][ROOMS_ACROSS] = {
        { 0, 1, 1, 0 },
        { 1, 1, 1, 0 },
        { 0, 2, 0, 0 }
    };

protected:
    void updateBoss(float deltaTime) override;

public:
    LevelA(Vector2 origin, const char *bgHexCode);

    void initialise() override;
};

#endif // LEVELA_H
