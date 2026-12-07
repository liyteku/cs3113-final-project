#ifndef MENU_H
#define MENU_H

#include "Scene.h"

class Menu : public Scene {
private:
    SceneID mType; // MENU, LOSE, WIN or GOOD_END
    Texture2D mPicture = {};
    Sound mVictorySound = {};

public:
    Menu(Vector2 origin, const char *bgHexCode, SceneID type);
    ~Menu();

    void initialise() override;
    void processInput() override;
    void update(float deltaTime) override;
    void render() override;
    void renderUI() override;
    void shutdown() override;
};

#endif
