#ifndef SCENE_H
#define SCENE_H

#include "Entity.h"

struct GameState
{
    Entity *xochitl = nullptr;
    Map    *map = nullptr;

    Music bgm = {};
    Sound jumpSound = {};

    SceneID nextSceneID = NO_SCENE;
    float darkness = 1.0f; // light falloff
    bool isHurt = false; // red flash
    Vector2 cameraTarget = { 0.0f, 0.0f }; // centre of the current room
};

class Scene
{
protected:
    GameState   mGameState;
    Vector2     mOrigin;
    const char *mBGColourHexCode = "#000000";

public:
    Scene();
    Scene(Vector2 origin, const char *bgHexCode);
    virtual ~Scene() {}

    virtual void initialise() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;
    virtual void shutdown() = 0;
    virtual void processInput() {}
    virtual void renderUI() {}

    GameState   getState()           const { return mGameState;       }
    Vector2     getOrigin()          const { return mOrigin;          }
    const char *getBGColourHexCode() const { return mBGColourHexCode; }
};

#endif // SCENE_H
