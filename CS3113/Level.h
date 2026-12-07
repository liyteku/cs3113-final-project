#ifndef LEVEL_H
#define LEVEL_H

#include "Scene.h"

// a level is 4 * 3 rooms, each room 15 * 9 tiles
constexpr int ROOM_WIDTH = 14; // next room starts 14 tiles over
constexpr int ROOM_HEIGHT = 8;
constexpr int ROOMS_ACROSS = 4;
constexpr int ROOMS_DOWN = 3;
constexpr int LEVEL_WIDTH = ROOMS_ACROSS * ROOM_WIDTH + 1;
constexpr int LEVEL_HEIGHT = ROOMS_DOWN * ROOM_HEIGHT + 1;
constexpr int MAX_ENEMIES = 40;
constexpr int MAX_BULLETS = 40;

// shared gameplay for all levels
class Level : public Scene
{
protected:
    SceneID mNextScene = NO_SCENE;

    // map
    unsigned int mLevelData[LEVEL_WIDTH * LEVEL_HEIGHT] = {};
    unsigned int mWallData[LEVEL_WIDTH * LEVEL_HEIGHT] = {};
    unsigned int mFloorData[LEVEL_WIDTH * LEVEL_HEIGHT] = {};
    Map *mFloor = nullptr;

    // rooms
    int mRoom = 0;
    bool mDoorsLocked = false;

    Entity *mExit = nullptr;
    int mExitRoom = 0;

    Entity *mEnemies[MAX_ENEMIES] = {};
    int mEnemyHealth[MAX_ENEMIES] = {};
    int mEnemyRoom[MAX_ENEMIES] = {};
    int mEnemyCount = 0;

    Entity *mBoss = nullptr;
    float mBossTimer = 0.0f;
    float mBossAngle = 0.0f;
    bool mBossHurt = false;
    const char *mBossMessage = ""; // shown when the boss dies

    Entity *mBullets[MAX_BULLETS] = {};
    Entity *mEnemyBullets[MAX_BULLETS] = {};

    Entity *mBomb = nullptr;
    Entity *mExplosion = nullptr;
    float mBombTimer = 0.0f;
    float mExplosionTimer = 0.0f;

    const char *mMessage = "";
    float mMessageTimer = 0.0f;

    int mPlayerHealth = 0;
    float mHurtTimer = 0.0f;
    float mShootTimer = 0.0f;
    float mTurretTimer = 0.0f;

    Sound mShootSound = {};
    Sound mEnemyShootSound = {};
    Sound mHitSound = {};
    Sound mExplodeSound = {};
    Sound mHurtSound = {};
    Sound mDoorSound = {};

    // building
    void setup(int rooms[ROOMS_DOWN][ROOMS_ACROSS], const char *bgmPath, float darkness, SceneID nextScene);
    void buildMap(int rooms[ROOMS_DOWN][ROOMS_ACROSS]);
    void addDoor(int col, int row, int room, int nextRoom);
    void addTube(int col, int row, int tile);
    void addPlayer(int col, int row);
    void addExit(int col, int row);
    void addEnemy(int col, int row, AIType type);
    void addBoss(int col, int row, std::vector<int> frames, float size, int health);
    void spawnEnemy(Vector2 position, AIType type, int sprite, int speed, int health);
    Vector2 tilePosition(int col, int row);
    int tileAt(Vector2 position);
    int roomAt(Vector2 position);
    Vector2 roomCentre(int room);

    // gameplay
    void updateRoom();
    void setDoors(bool locked);
    void updateEnemies(float deltaTime);
    void updateBullets(float deltaTime);
    void updateBomb(float deltaTime);
    void explode(Vector2 position);
    void showExplosion(Vector2 position);
    void fire(Entity *bullets[], Vector2 position, Vector2 direction);
    void fireRing(Vector2 position, int count, float startAngle);
    void showMessage(const char *message);
    void hurtPlayer();
    void damageEnemy(int index, int damage);
    bool hitWall(Entity *entity);
    int countEnemies(int room);

    virtual void updateBoss(float deltaTime) {}

public:
    static constexpr float TILE_SIZE = 64.0f;
    static constexpr float HURT_TIME = 1.0f;
    static constexpr float SHOOT_COOLDOWN = 0.25f;
    static constexpr float TURRET_COOLDOWN = 1.5f;
    static constexpr float BOMB_FUSE = 1.5f;
    static constexpr float BOMB_RADIUS = 120.0f;
    static constexpr float MESSAGE_TIME = 8.0f;
    static constexpr int PLAYER_HEALTH = 5;
    static constexpr int BOMB_DAMAGE = 3;

    // tiles numbers
    static constexpr int DOOR_TILE = 4;
    static constexpr int VENT_TILE = 5;
    static constexpr int CRATE_TILE = 6;
    static constexpr int RED_TUBE_TILE = 7;
    static constexpr int GREEN_TUBE_TILE = 8;
    static constexpr int FLOOR_TILE = 11;
    static constexpr int FLOOR_ALT_TILE = 12;

    // room types in each level's room table
    static constexpr int SECRET_ROOM = 2;
    static constexpr int BOSS_ROOM = 3;

    // enemies columns
    static constexpr int SLIME_SPRITE = 0;
    static constexpr int CHASER_SPRITE = 1;
    static constexpr int TURRET_SPRITE = 2;

    Level(Vector2 origin, const char *bgHexCode);
    ~Level();

    void processInput() override;
    void update(float deltaTime) override;
    void render() override;
    void renderUI() override;
    void shutdown() override;
};

#endif
