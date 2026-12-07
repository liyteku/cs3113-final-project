/**
* Author: Lewis Zhao
* Assignment: Alien Ruins
* Date due: Monday, Dec 7th, 2:00pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

// Assets:
// SciFi Dungeon Tilese - https://thetra00.itch.io/scifi-dungeontileset-thretra00
// Dark Sci-Fi Audio Pack - https://srg774.itch.io/dark-sci-fi-audio-pack
// Kenney Sci-Fi Sounds - https://kenney.nl/assets/sci-fi-sounds

#include "CS3113/ShaderProgram.h"
#include "CS3113/Menu.h"
#include "CS3113/LevelA.h"
#include "CS3113/LevelB.h"
#include "CS3113/LevelC.h"

// Global Constants
constexpr int SCREEN_WIDTH  = 1000,
              SCREEN_HEIGHT = 600,
              FPS           = 120;

constexpr Vector2 ORIGIN = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };

constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;

// Global Variables
AppStatus gAppStatus   = RUNNING;
float gPreviousTicks   = 0.0f,
      gTimeAccumulator = 0.0f;

Scene                     *gCurrentScene = nullptr;
std::map<SceneID, Scene *> gLevels       = {};

Effects *gEffects = nullptr;

Camera2D gCamera = { 0 };
ShaderProgram gShader;
Vector2 gLightPosition = { 0.0f, 0.0f };

// Function Declarations
void switchToScene(Scene *scene);
void initialise();
void processInput();
void update();
void render();
void shutdown();

void switchToScene(Scene *scene)
{
    if (gCurrentScene) gCurrentScene->shutdown();
    gCurrentScene = scene;
    gCurrentScene->initialise();
    gCamera.target = gCurrentScene->getState().cameraTarget;
    gEffects->start(FADEIN);
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Alien Ruins");
    InitAudioDevice();

    gShader.load("shaders/vertex.glsl", "shaders/fragment.glsl");

    gLevels[MENU] = new Menu(ORIGIN, "#000000", MENU);
    gLevels[LEVEL_A] = new LevelA(ORIGIN, "#000000");
    gLevels[LEVEL_B] = new LevelB(ORIGIN, "#000000");
    gLevels[LEVEL_C] = new LevelC(ORIGIN, "#000000");
    gLevels[LOSE] = new Menu(ORIGIN, "#000000", LOSE);
    gLevels[WIN] = new Menu(ORIGIN, "#000000", WIN);
    gLevels[GOOD_END] = new Menu(ORIGIN, "#000000", GOOD_END);

    gCamera.offset   = ORIGIN;
    gCamera.rotation = 0.0f;
    gCamera.zoom     = SCREEN_WIDTH / ((ROOM_WIDTH + 1) * Level::TILE_SIZE); // one room fills the screen

    gEffects = new Effects(ORIGIN, (float) SCREEN_WIDTH * 1.5f, (float) SCREEN_HEIGHT * 1.5f);
    gEffects->setEffectSpeed(1.0f);

    switchToScene(gLevels[MENU]);

    SetTargetFPS(FPS);
}

void processInput()
{
    gCurrentScene->processInput();
    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;
}

void update()
{
    float ticks = (float) GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks  = ticks;

    deltaTime += gTimeAccumulator;

    if (deltaTime < FIXED_TIMESTEP)
    {
        gTimeAccumulator = deltaTime;
        return;
    }

    while (deltaTime >= FIXED_TIMESTEP)
    {
        gCurrentScene->update(FIXED_TIMESTEP);

        // camera slides to the player's room, light follows player
        Entity *player = gCurrentScene->getState().xochitl;

        if (player != nullptr) {
            Vector2 cameraTarget = gCurrentScene->getState().cameraTarget;
            panCamera(&gCamera, &cameraTarget);
            gLightPosition = player->getPosition();
        }

        // overlay is drawn in screen space
        Vector2 screenCentre = ORIGIN;
        gEffects->update(FIXED_TIMESTEP, &screenCentre);

        deltaTime -= FIXED_TIMESTEP;
    }

    gTimeAccumulator = deltaTime;
}

void render()
{
    BeginDrawing();
    BeginMode2D(gCamera);
    gShader.begin();

    gShader.setVector2("lightPosition", gLightPosition);
    gShader.setFloat("darkness", gCurrentScene->getState().darkness);
    gShader.setInt("isHurt", gCurrentScene->getState().isHurt ? 1 : 0);
    gCurrentScene->render();

    gShader.end();
    EndMode2D();

    gCurrentScene->renderUI();
    gEffects->render();
    EndDrawing();
}

void shutdown()
{
    for (std::pair<const SceneID, Scene *> &entry : gLevels)
        delete entry.second;
    gLevels.clear();

    delete gEffects;
    gEffects = nullptr;

    gShader.unload();

    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();

        if (gCurrentScene->getState().nextSceneID != NO_SCENE)
        {
            SceneID id = gCurrentScene->getState().nextSceneID;
            switchToScene(gLevels[id]);
        }

        render();
    }

    shutdown();

    return 0;
}
