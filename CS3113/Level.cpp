#include "Level.h"

// one room, every room starts from this
// 1 wall, 2 porthole, 3 window, 6 crate, 0 floor
const unsigned int ROOM_DATA[ROOM_HEIGHT + 1][ROOM_WIDTH + 1] = {
    { 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1 },
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }
};

// same frames for every direction
std::map<Direction, std::vector<int>> allDirections(std::vector<int> frames)
{
    return { { LEFT, frames }, { UP, frames }, { RIGHT, frames }, { DOWN, frames } };
}

Level::Level(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

Level::~Level() { shutdown(); }

void Level::setup(int rooms[ROOMS_DOWN][ROOMS_ACROSS], const char *bgmPath, float darkness, SceneID nextScene)
{
    mGameState.nextSceneID = NO_SCENE;
    mGameState.darkness = darkness;
    mGameState.isHurt = false;
    mNextScene = nextScene;

    mPlayerHealth = PLAYER_HEALTH;
    mHurtTimer = 0.0f;
    mShootTimer = 0.0f;
    mTurretTimer = TURRET_COOLDOWN;
    mBossTimer = 1.0f;
    mBossAngle = 0.0f;
    mBossHurt = false;
    mMessageTimer = 0.0f;
    mEnemyCount = 0;
    mBoss = nullptr;
    mDoorsLocked = false;

    // music
    mGameState.bgm = LoadMusicStream(bgmPath);
    PlayMusicStream(mGameState.bgm);

    // sound effects
    mShootSound = LoadSound("assets/Audio/laserSmall_000.ogg");
    mEnemyShootSound = LoadSound("assets/Audio/laserRetro_000.ogg");
    mHitSound = LoadSound("assets/Audio/impactMetal_000.ogg");
    mExplodeSound = LoadSound("assets/Audio/explosionCrunch_000.ogg");
    mHurtSound = LoadSound("assets/Audio/forceField_000.ogg");
    mDoorSound = LoadSound("assets/Audio/doorOpen_000.ogg");

    // balance with bgm
    SetSoundVolume(mShootSound, 0.6f);
    SetSoundVolume(mEnemyShootSound, 0.15f);
    SetSoundVolume(mHitSound, 0.7f);
    SetSoundVolume(mExplodeSound, 0.5f);
    SetSoundVolume(mHurtSound, 0.3f);
    SetSoundVolume(mDoorSound, 0.5f);

    buildMap(rooms);

    // walls
    for (int i = 0; i < LEVEL_WIDTH * LEVEL_HEIGHT; i++) {
        if (mLevelData[i] == DOOR_TILE) mWallData[i] = 0;
        else mWallData[i] = mLevelData[i];
    }

    mGameState.map = new Map(LEVEL_WIDTH, LEVEL_HEIGHT, mWallData, "assets/tiles.png", TILE_SIZE, 4, 3, mOrigin);

    // floor
    mFloor = new Map(LEVEL_WIDTH, LEVEL_HEIGHT, mFloorData, "assets/tiles.png", TILE_SIZE, 4, 3, mOrigin);

    // bullet pools
    for (int i = 0; i < MAX_BULLETS; i++) {
        mBullets[i] = new Entity({ 0.0f, 0.0f }, { 64.0f, 64.0f }, "assets/bullets.png", ATLAS, { 1, 2 }, allDirections({ 0 }), EMPTY);
        mBullets[i]->setColliderDimensions({ 16.0f, 16.0f });
        mBullets[i]->setSpeed(600);
        mBullets[i]->deactivate();

        mEnemyBullets[i] = new Entity({ 0.0f, 0.0f }, { 64.0f, 64.0f }, "assets/bullets.png", ATLAS, { 1, 2 }, allDirections({ 1 }), EMPTY);
        mEnemyBullets[i]->setColliderDimensions({ 16.0f, 16.0f });
        mEnemyBullets[i]->setSpeed(300);
        mEnemyBullets[i]->deactivate();
    }

    // bomb and explosion wait here until used
    mBomb = new Entity({ 0.0f, 0.0f }, { 64.0f, 64.0f }, "assets/items.png", BLOCK);
    mBomb->deactivate();

    mExplosion = new Entity({ 0.0f, 0.0f }, { 192.0f, 192.0f }, "assets/explosion.png", EMPTY);
    mExplosion->deactivate();
}

void Level::buildMap(int rooms[ROOMS_DOWN][ROOMS_ACROSS])
{
    // start empty, floor everywhere
    for (int i = 0; i < LEVEL_WIDTH * LEVEL_HEIGHT; i++) {
        mLevelData[i] = 0;

        if (i % 7 == 0) mFloorData[i] = FLOOR_ALT_TILE;
        else mFloorData[i] = FLOOR_TILE;
    }

    // copy the room into every spot of the table that has one
    for (int roomRow = 0; roomRow < ROOMS_DOWN; roomRow++) {
        for (int roomCol = 0; roomCol < ROOMS_ACROSS; roomCol++) {
            int type = rooms[roomRow][roomCol];
            if (type == 0) continue;

            // top left tile of this room
            int left = roomCol * ROOM_WIDTH;
            int top = roomRow * ROOM_HEIGHT;

            for (int row = 0; row <= ROOM_HEIGHT; row++) {
                for (int col = 0; col <= ROOM_WIDTH; col++) {
                    unsigned int tile = ROOM_DATA[row][col];
                    if (type == SECRET_ROOM && tile == CRATE_TILE) tile = 0;
                    mLevelData[(top + row) * LEVEL_WIDTH + left + col] = tile;
                }
            }

            // tubes on the top wall
            if (type == SECRET_ROOM) {
                addTube(left + 4, top, RED_TUBE_TILE);
                addTube(left + 10, top, RED_TUBE_TILE);
            }
            if (type == BOSS_ROOM) {
                for (int col = 2; col <= 12; col += 2) addTube(left + col, top, GREEN_TUBE_TILE);
            }
        }
    }

    for (int roomRow = 0; roomRow < ROOMS_DOWN; roomRow++) {
        for (int roomCol = 0; roomCol < ROOMS_ACROSS; roomCol++) {
            int left = roomCol * ROOM_WIDTH;
            int top = roomRow * ROOM_HEIGHT;

            // middle of the right wall and the bottom wall
            if (roomCol + 1 < ROOMS_ACROSS)
                addDoor(left + ROOM_WIDTH, top + ROOM_HEIGHT / 2, rooms[roomRow][roomCol], rooms[roomRow][roomCol + 1]);

            if (roomRow + 1 < ROOMS_DOWN)
                addDoor(left + ROOM_WIDTH / 2, top + ROOM_HEIGHT, rooms[roomRow][roomCol], rooms[roomRow + 1][roomCol]);
        }
    }
}

void Level::addDoor(int col, int row, int room, int nextRoom)
{
    if (room == 0 || nextRoom == 0) return;

    // secret rooms hide behind a cracked vent
    if (room == SECRET_ROOM || nextRoom == SECRET_ROOM) mLevelData[row * LEVEL_WIDTH + col] = VENT_TILE;
    else mLevelData[row * LEVEL_WIDTH + col] = DOOR_TILE;
}

void Level::addTube(int col, int row, int tile)
{
    // top half is part of the wall
    mLevelData[row * LEVEL_WIDTH + col] = tile;

    // bottom half is only drawn on the floor
    mFloorData[(row + 1) * LEVEL_WIDTH + col] = tile + 2;
}

Vector2 Level::tilePosition(int col, int row)
{
    // centre of a map tile
    return {
        mGameState.map->getLeftBoundary() + col * TILE_SIZE + TILE_SIZE / 2.0f,
        mGameState.map->getTopBoundary() + row * TILE_SIZE + TILE_SIZE / 2.0f
    };
}

int Level::tileAt(Vector2 position)
{
    // map index at a world position, -1 if outside
    int col = (int) floorf((position.x - mGameState.map->getLeftBoundary()) / TILE_SIZE);
    int row = (int) floorf((position.y - mGameState.map->getTopBoundary()) / TILE_SIZE);

    if (col < 0 || col >= LEVEL_WIDTH || row < 0 || row >= LEVEL_HEIGHT) return -1;

    return row * LEVEL_WIDTH + col;
}

int Level::roomAt(Vector2 position)
{
    // rooms are numbered 0-11, left to right, top to bottom
    int index = tileAt(position);
    int roomCol = index % LEVEL_WIDTH / ROOM_WIDTH;
    int roomRow = index / LEVEL_WIDTH / ROOM_HEIGHT;

    return roomRow * ROOMS_ACROSS + roomCol;
}

Vector2 Level::roomCentre(int room)
{
    int col = (room % ROOMS_ACROSS) * ROOM_WIDTH + ROOM_WIDTH / 2;
    int row = (room / ROOMS_ACROSS) * ROOM_HEIGHT + ROOM_HEIGHT / 2;

    return tilePosition(col, row);
}

void Level::addPlayer(int col, int row)
{
    // row 0 right, row 1 left
    std::vector<int> rightFrames = { 0, 1, 2 };
    std::vector<int> leftFrames = { 3, 4, 5 };
    std::map<Direction, std::vector<int>> atlas = {
        { LEFT, leftFrames }, { UP, rightFrames }, { RIGHT, rightFrames }, { DOWN, rightFrames }
    };

    mGameState.xochitl = new Entity(tilePosition(col, row), { 64.0f, 64.0f }, "assets/player.png", ATLAS, { 2, 3 }, atlas, PLAYER);
    mGameState.xochitl->setSpeed(250);
    mGameState.xochitl->setFrameSpeed(6);
    mGameState.xochitl->setColliderDimensions({ 40.0f, 48.0f });

    // camera starts on this room
    mRoom = roomAt(tilePosition(col, row));
    mGameState.cameraTarget = roomCentre(mRoom);
}

void Level::addExit(int col, int row)
{
    // green beacon, 2 tiles tall, shows up when its room is clear
    Vector2 position = tilePosition(col, row);
    position.y -= TILE_SIZE / 2.0f;

    mExit = new Entity(position, { 64.0f, 128.0f }, "assets/exit.png", BLOCK);
    mExit->setColliderDimensions({ 48.0f, 64.0f });
    mExit->deactivate();
    mExitRoom = roomAt(tilePosition(col, row));
}

void Level::addEnemy(int col, int row, AIType type)
{
    Vector2 position = tilePosition(col, row);

    if (type == CHASER) spawnEnemy(position, CHASER, CHASER_SPRITE, 120, 3);
    else if (type == TURRET) spawnEnemy(position, TURRET, TURRET_SPRITE, 0, 4);
    else spawnEnemy(position, PATROLLER, SLIME_SPRITE, 100, 2);
}

void Level::spawnEnemy(Vector2 position, AIType type, int sprite, int speed, int health)
{
    if (mEnemyCount >= MAX_ENEMIES) return;

    // frame 1 on top row, frame 2 below
    Entity *enemy = new Entity(
        position, { 64.0f, 64.0f }, "assets/enemies.png", ATLAS, { 2, 3 },
        allDirections({ sprite, sprite + 3 }), NPC
    );
    enemy->setAIType(type);
    enemy->setAIState(IDLE);
    enemy->setSpeed(speed);
    enemy->setFrameSpeed(6);
    enemy->setColliderDimensions({ 44.0f, 44.0f });

    mEnemies[mEnemyCount] = enemy;
    mEnemyHealth[mEnemyCount] = health;
    mEnemyRoom[mEnemyCount] = roomAt(position);
    mEnemyCount++;
}

void Level::addBoss(int col, int row, std::vector<int> frames, float size, int health)
{
    if (mEnemyCount >= MAX_ENEMIES) return;

    mBoss = new Entity(tilePosition(col, row), { size, size }, "assets/bosses.png", ATLAS, { 2, 4 }, allDirections(frames), NPC);
    mBoss->setAIType(CHASER);
    mBoss->setAIState(IDLE);
    mBoss->setSpeed(70);
    mBoss->setFrameSpeed(4);
    mBoss->setColliderDimensions({ size * 0.6f, size * 0.6f });

    mEnemies[mEnemyCount] = mBoss;
    mEnemyHealth[mEnemyCount] = health;
    mEnemyRoom[mEnemyCount] = roomAt(tilePosition(col, row));
    mEnemyCount++;
}


void Level::processInput()
{
    Entity *player = mGameState.xochitl;
    player->resetMovement();

    // move
    if (IsKeyDown(KEY_W)) player->moveUp();
    else if (IsKeyDown(KEY_S)) player->moveDown();

    if (IsKeyDown(KEY_A)) player->moveLeft();
    else if (IsKeyDown(KEY_D)) player->moveRight();

    if (GetLength(player->getMovement()) > 1.0f) player->normaliseMovement();

    // place a bomb, one at a time
    if (IsKeyPressed(KEY_SPACE) && !mBomb->isActive()) {
        mBomb->setPosition(player->getPosition());
        mBomb->activate();
        mBombTimer = BOMB_FUSE;
    }

    // shoot
    if (mShootTimer > 0.0f) return;

    Vector2 direction = { 0.0f, 0.0f };

    if (IsKeyDown(KEY_LEFT)) direction = { -1.0f, 0.0f };
    else if (IsKeyDown(KEY_RIGHT)) direction = { 1.0f, 0.0f };
    else if (IsKeyDown(KEY_UP)) direction = { 0.0f, -1.0f };
    else if (IsKeyDown(KEY_DOWN)) direction = { 0.0f, 1.0f };

    if (direction.x == 0.0f && direction.y == 0.0f) return;

    fire(mBullets, player->getPosition(), direction);
    PlaySound(mShootSound);
    mShootTimer = SHOOT_COOLDOWN;
}

void Level::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    Entity *player = mGameState.xochitl;

    // timers
    mShootTimer -= deltaTime;
    mHurtTimer -= deltaTime;
    mMessageTimer -= deltaTime;
    mGameState.isHurt = mHurtTimer > HURT_TIME / 2.0f;

    player->update(deltaTime, nullptr, mGameState.map, nullptr, 0);

    updateEnemies(deltaTime);
    updateBullets(deltaTime);
    updateBomb(deltaTime);
    updateRoom();

    // exit shows up once its room is clear
    if (countEnemies(mExitRoom) == 0) mExit->activate();
    if (player->isColliding(mExit)) mGameState.nextSceneID = mNextScene;

    if (mPlayerHealth <= 0) mGameState.nextSceneID = LOSE;
}

void Level::updateRoom()
{
    Entity *player = mGameState.xochitl;
    int room = roomAt(player->getPosition());

    // walked into another room
    if (room != mRoom) {
        mRoom = room;
        mGameState.cameraTarget = roomCentre(room);

        for (int i = 0; i < MAX_BULLETS; i++) {
            mBullets[i]->deactivate();
            mEnemyBullets[i]->deactivate();
        }
    }

    int enemies = countEnemies(mRoom);

    // player's tile inside this room
    int index = tileAt(player->getPosition());
    int col = index % LEVEL_WIDTH % ROOM_WIDTH;
    int row = index / LEVEL_WIDTH % ROOM_HEIGHT;
    bool awayFromDoors = col >= 2 && col <= ROOM_WIDTH - 2 && row >= 2 && row <= ROOM_HEIGHT - 2;

    // lock the doors once the player is in, open them when the room is clear
    if (!mDoorsLocked && enemies > 0 && awayFromDoors) setDoors(true);
    if (mDoorsLocked && enemies == 0) setDoors(false);
}

void Level::setDoors(bool locked)
{
    // only the current room's doors can be seen
    for (int i = 0; i < LEVEL_WIDTH * LEVEL_HEIGHT; i++) {
        if (mLevelData[i] != DOOR_TILE) continue;

        if (locked) mWallData[i] = DOOR_TILE;
        else mWallData[i] = 0;
    }

    mDoorsLocked = locked;
    PlaySound(mDoorSound);
}

void Level::updateEnemies(float deltaTime)
{
    Entity *player = mGameState.xochitl;

    // turrets share one timer
    mTurretTimer -= deltaTime;
    bool turretsFire = mTurretTimer <= 0.0f;
    if (turretsFire) mTurretTimer = TURRET_COOLDOWN;

    for (int i = 0; i < mEnemyCount; i++) {
        Entity *enemy = mEnemies[i];
        if (!enemy->isActive() || mEnemyRoom[i] != mRoom) continue;

        enemy->update(deltaTime, player, mGameState.map, nullptr, 0);

        // touching hurts
        if (enemy->isColliding(player)) hurtPlayer();

        // turrets fire
        if (enemy->getAIType() == TURRET && turretsFire) {
            Vector2 direction = Vector2Subtract(player->getPosition(), enemy->getPosition());
            Normalise(&direction);
            fire(mEnemyBullets, enemy->getPosition(), direction);
            PlaySound(mEnemyShootSound);
        }
    }

    // boss attacks after it sees the player
    if (mBoss != nullptr && mBoss->isActive() && mBoss->getAIState() == FOLLOWING) updateBoss(deltaTime);
}

void Level::updateBullets(float deltaTime)
{
    Entity *player = mGameState.xochitl;

    for (int i = 0; i < MAX_BULLETS; i++) {
        // player bullet
        Entity *bullet = mBullets[i];

        if (bullet->isActive()) {
            bullet->update(deltaTime, nullptr, mGameState.map, nullptr, 0);
            if (hitWall(bullet)) bullet->deactivate();

            for (int j = 0; j < mEnemyCount && bullet->isActive(); j++) {
                if (mEnemyRoom[j] != mRoom || !bullet->isColliding(mEnemies[j])) continue;

                bullet->deactivate();
                damageEnemy(j, 1);
            }
        }

        // enemy bullet
        Entity *enemyBullet = mEnemyBullets[i];

        if (enemyBullet->isActive()) {
            enemyBullet->update(deltaTime, nullptr, mGameState.map, nullptr, 0);
            if (hitWall(enemyBullet)) enemyBullet->deactivate();

            if (player->isColliding(enemyBullet)) {
                enemyBullet->deactivate();
                hurtPlayer();
            }
        }
    }
}

void Level::updateBomb(float deltaTime)
{
    // explosion stays on screen for a moment
    mExplosionTimer -= deltaTime;
    if (mExplosionTimer <= 0.0f) mExplosion->deactivate();

    if (!mBomb->isActive()) return;

    mBombTimer -= deltaTime;
    if (mBombTimer <= 0.0f) explode(mBomb->getPosition());
}

void Level::explode(Vector2 position)
{
    mBomb->deactivate();
    showExplosion(position);

    // hurt enemies nearby
    for (int i = 0; i < mEnemyCount; i++) {
        if (!mEnemies[i]->isActive() || mEnemyRoom[i] != mRoom) continue;

        if (Vector2Distance(mEnemies[i]->getPosition(), position) < BOMB_RADIUS)
            damageEnemy(i, BOMB_DAMAGE);
    }

    // open door
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int index = tileAt({ position.x + dx * TILE_SIZE, position.y + dy * TILE_SIZE });
            if (index < 0 || mWallData[index] != VENT_TILE) continue;

            mWallData[index] = 0;
            PlaySound(mDoorSound);
        }
    }
}

void Level::showExplosion(Vector2 position)
{
    mExplosion->setPosition(position);
    mExplosion->activate();
    mExplosionTimer = 0.3f;
    PlaySound(mExplodeSound);
}

void Level::fire(Entity *bullets[], Vector2 position, Vector2 direction)
{
    // use the first free bullet
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i]->isActive()) continue;

        bullets[i]->setPosition(position);
        bullets[i]->setMovement(direction);
        bullets[i]->activate();
        return;
    }
}

void Level::fireRing(Vector2 position, int count, float startAngle)
{
    // enemy bullets in a circle
    for (int i = 0; i < count; i++) {
        float angle = startAngle + i * 2.0f * PI / count;
        fire(mEnemyBullets, position, { cosf(angle), sinf(angle) });
    }

    PlaySound(mEnemyShootSound);
}

void Level::showMessage(const char *message)
{
    mMessage = message;
    mMessageTimer = MESSAGE_TIME;
}

void Level::hurtPlayer()
{
    // short invincibility after a hit
    if (mHurtTimer > 0.0f) return;
    mPlayerHealth--;
    mHurtTimer = HURT_TIME;
    PlaySound(mHurtSound);
}

void Level::damageEnemy(int index, int damage)
{
    if (mEnemies[index] == mBoss) mBossHurt = true;
    mEnemyHealth[index] -= damage;
    PlaySound(mHitSound);
    if (mEnemyHealth[index] > 0) return;
    mEnemies[index]->deactivate();
    PlaySound(mExplodeSound);
    if (mEnemies[index] == mBoss) showMessage(mBossMessage);
}

bool Level::hitWall(Entity *entity)
{
    return entity->isCollidingLeft() || entity->isCollidingRight() ||
           entity->isCollidingTop() || entity->isCollidingBottom();
}

int Level::countEnemies(int room)
{
    int count = 0;
    for (int i = 0; i < mEnemyCount; i++){
        if (mEnemies[i]->isActive() && mEnemyRoom[i] == room) count++;
    }
    return count;
}


void Level::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    mFloor->render();
    mGameState.map->render();
    mExit->render();
    mBomb->render();

    for (int i = 0; i < mEnemyCount; i++) mEnemies[i]->render();

    for (int i = 0; i < MAX_BULLETS; i++)
    {
        mBullets[i]->render();
        mEnemyBullets[i]->render();
    }

    mGameState.xochitl->render();
    mExplosion->render();
}

void Level::renderUI()
{
    // health as red squares
    DrawText("HP", 20, 20, 30, WHITE);

    for (int i = 0; i < mPlayerHealth; i++) {
        DrawRectangle(70 + i * 30, 22, 20, 20, RED);
    }

    // message at the bottom
    if (mMessageTimer > 0.0f)
    {
        DrawRectangle(0, 500, 1000, 100, { 0, 0, 0, 200 });
        DrawText(mMessage, 30, 518, 25, WHITE);
    }
}


void Level::shutdown()
{
    delete mGameState.xochitl;
    mGameState.xochitl = nullptr;
    delete mGameState.map;
    mGameState.map = nullptr;
    delete mFloor;
    mFloor = nullptr;
    delete mExit;
    mExit = nullptr;
    for (int i = 0; i < mEnemyCount; i++) {
        delete mEnemies[i];
        mEnemies[i] = nullptr;
    }
    mEnemyCount = 0;
    mBoss = nullptr;
    for (int i = 0; i < MAX_BULLETS; i++) {
        delete mBullets[i];
        mBullets[i] = nullptr;
        delete mEnemyBullets[i];
        mEnemyBullets[i] = nullptr;
    }
    delete mBomb;
    mBomb = nullptr;
    delete mExplosion;
    mExplosion = nullptr;
    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    UnloadSound(mShootSound);
    UnloadSound(mEnemyShootSound);
    UnloadSound(mHitSound);
    UnloadSound(mExplodeSound);
    UnloadSound(mHurtSound);
    UnloadSound(mDoorSound);
    mShootSound = {};
    mEnemyShootSound = {};
    mHitSound = {};
    mExplodeSound = {};
    mHurtSound = {};
    mDoorSound = {};
}
