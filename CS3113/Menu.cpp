#include "Menu.h"

Menu::Menu(Vector2 origin, const char *bgHexCode, SceneID type)
    : Scene{ origin, bgHexCode }, mType{ type } {}

Menu::~Menu() { shutdown(); }

void Menu::initialise() {
    mGameState.nextSceneID = NO_SCENE;
    mGameState.bgm = LoadMusicStream("assets/BGM/Airy.mp3");
    PlayMusicStream(mGameState.bgm);

    // ending pictures
    if (mType == LOSE) mPicture = LoadTexture("assets/lose.png");
    if (mType == WIN) mPicture = LoadTexture("assets/win.png");
    if (mType == GOOD_END) mPicture = LoadTexture("assets/good_end.png");

    if (mType == WIN || mType == GOOD_END) {
        mVictorySound = LoadSound("assets/BGM/Victory.mp3");
        PlaySound(mVictorySound);
    }
}

void Menu::processInput() {
    if (!IsKeyPressed(KEY_ENTER)) return;
    if (mType == MENU) mGameState.nextSceneID = LEVEL_A;
    else mGameState.nextSceneID = MENU;
}

void Menu::update(float deltaTime) {
    UpdateMusicStream(mGameState.bgm);
}

void Menu::render() {
    ClearBackground(ColorFromHex(mBGColourHexCode));
}

void Menu::renderUI() {
    if (mType != MENU) {
        DrawTexture(mPicture, 0, 0, WHITE);
        return;
    }
    DrawText("Alien Ruins", 100, 90, 70, GREEN);
    DrawText("Press enter to start", 100, 190, 35, WHITE);
    DrawText("WASD - move", 100, 280, 25, LIGHTGRAY);
    DrawText("Arrow keys - shoot", 100, 315, 25, LIGHTGRAY);
    DrawText("Space - bomb", 100, 350, 25, LIGHTGRAY);
    DrawText("Clear a room to open its doors", 100, 385, 25, LIGHTGRAY);
    DrawText("Try to find secret rooms to unlock true ending", 100, 420, 25, LIGHTGRAY);
}

void Menu::shutdown() {
    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    UnloadTexture(mPicture);
    mPicture = {};
    UnloadSound(mVictorySound);
    mVictorySound = {};
}
