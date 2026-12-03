/*
Author: Moisés Bryan Carneiro Roja

Game module implementation: resources, game logic and drawing.
*/

#include "game.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Each row is one wall segment: { x, y, z, rotation around Y in degrees }
static const float WALL_TRANSFORMS[WALL_COUNT][4] = {
    {  12.0f, 2.5f,  16.0f,  0.0f }, {   0.0f, 2.5f,  16.0f,  0.0f }, { -12.0f, 2.5f,  16.0f,  0.0f },
    {  12.0f, 2.5f, -16.0f,  0.0f }, {   0.0f, 2.5f, -16.0f,  0.0f }, { -12.0f, 2.5f, -16.0f,  0.0f },
    {  16.5f, 2.5f, -10.0f, 90.0f }, {  16.5f, 2.5f,   2.0f, 90.0f }, {  16.5f, 2.5f,  14.0f, 90.0f },
    { -16.5f, 2.5f,  10.0f, 90.0f }, { -16.5f, 2.5f,  -2.0f, 90.0f }, { -16.5f, 2.5f, -14.0f, 90.0f }
};

static const Vector3 CAMERA_START_POSITION = { 4.0f, 2.0f, 4.0f };
static const Vector3 CAMERA_START_TARGET = { 0.0f, 1.8f, 0.0f };

// Resources
static bool LoadResources(GameResources *resources);
static void UnloadResources(GameResources *resources);

// Game flow
static void ResetGame(Game *game);
static void UpdateNameInput(Game *game);
static void StartGame(Game *game);
static void EndGame(Game *game);
static void UpdatePlaying(Game *game);

// Player
static void UpdatePlayerMovement(Game *game);
static void UpdateAttack(Game *game);
static void UpdateSword(SwordAnimation *sword, const Player *player, Camera camera);
static void KeepPlayerInsideArena(Camera *camera, Vector3 oldPosition, Vector3 oldTarget);

// Enemies
static void SpawnEnemy(Enemy *enemy);
static bool AddEnemy(Game *game);
static void UpdateEnemies(Game *game, BoundingBox playerBox, BoundingBox attackRange);
static void MoveEnemyTowards(Enemy *enemy, Vector3 target, float delta);
static bool IsEnemyRisen(Enemy enemy);
static BoundingBox GetEnemyBounds(Vector3 position);

// Drawing
static void DrawNameScreen(const Game *game);
static void DrawPlaying(const Game *game);
static void DrawGameOver(const Game *game);
static void DrawWalls(Model wallModel, const float walls[][4], int count);
static void DrawEnemies(const Enemy enemies[], int count);
static void DrawCenteredText(const char text[], int y, int fontSize, Color color);

// Utilities
static int RandomRange(int min, int max);


/* ------------------------------------------------------------------------- */
/* Public functions                                                          */
/* ------------------------------------------------------------------------- */

bool InitGame(Game *game)
{
    srand((unsigned int)time(NULL));

    if (!InitScoreTable(&game->scores))
    {
        return false;
    }
    LoadScores(&game->scores, SCORE_FILE_PATH);

    if (!LoadResources(&game->resources))
    {
        return false;
    }

    game->enemyCount = START_ENEMIES;
    game->enemies = malloc(game->enemyCount * sizeof(Enemy));
    if (game->enemies == NULL)
    {
        fprintf(stderr, "ERROR: could not allocate memory for the enemies.\n");
        return false;
    }

    game->camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    game->camera.fovy = 60.0f;
    game->camera.projection = CAMERA_PERSPECTIVE;

    game->player.name[0] = '\0';
    game->state = STATE_ENTER_NAME;
    ResetGame(game);
    return true;
}

void UpdateGame(Game *game)
{
    if (IsMusicValid(game->resources.music)) UpdateMusicStream(game->resources.music);

    switch (game->state)
    {
        case STATE_ENTER_NAME:
            UpdateNameInput(game);
            break;

        case STATE_PLAYING:
            UpdatePlaying(game);
            break;

        case STATE_GAME_OVER:
            if (IsKeyPressed(KEY_SPACE))
            {
                ResetGame(game);
                StartGame(game);
            }
            break;
    }
}

void DrawGame(const Game *game)
{
    BeginDrawing();
    ClearBackground(BLACK);

    switch (game->state)
    {
        case STATE_ENTER_NAME: DrawNameScreen(game); break;
        case STATE_PLAYING:    DrawPlaying(game);    break;
        case STATE_GAME_OVER:  DrawGameOver(game);   break;
    }

    DrawFPS(0, 0);
    EndDrawing();
}

void UnloadGame(Game *game)
{
    free(game->enemies);
    game->enemies = NULL;
    game->enemyCount = 0;

    FreeScoreTable(&game->scores);
    UnloadResources(&game->resources);
}


/* ------------------------------------------------------------------------- */
/* Resources                                                                 */
/* ------------------------------------------------------------------------- */

static bool LoadResources(GameResources *resources)
{
    resources->fxSlash = LoadSound("resources/slash.wav");
    resources->fxBegin = LoadSound("resources/begin.wav");
    resources->fxDeath = LoadSound("resources/death.wav");
    resources->music = LoadMusicStream("resources/music.mp3");
    resources->hud = LoadTexture("resources/hud.png");
    resources->wall = LoadTexture("resources/wall.png");
    resources->sword = LoadTexture("resources/sword.png");
    resources->crosshair = LoadTexture("resources/crosshair.png");

    // Music is optional: the game can still be played without it
    if (!IsMusicValid(resources->music))
    {
        fprintf(stderr, "WARNING: could not load \"resources/music.mp3\", playing without music.\n");
    }

    bool soundsOk = IsSoundValid(resources->fxSlash) && IsSoundValid(resources->fxBegin) &&
                    IsSoundValid(resources->fxDeath);
    bool texturesOk = IsTextureValid(resources->hud) && IsTextureValid(resources->wall) &&
                      IsTextureValid(resources->sword) && IsTextureValid(resources->crosshair);

    if (!soundsOk || !texturesOk)
    {
        fprintf(stderr, "ERROR: could not load the game resources. "
                        "Run the game from the project folder so \"resources/\" is found.\n");
        return false;
    }

    resources->wallModel = LoadModelFromMesh(GenMeshCube(WALL_WIDTH, WALL_HEIGHT, 0.0f));
    resources->wallModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = resources->wall;
    return true;
}

static void UnloadResources(GameResources *resources)
{
    // Unloading only what was loaded makes this safe after a partial load
    if (IsSoundValid(resources->fxSlash)) UnloadSound(resources->fxSlash);
    if (IsSoundValid(resources->fxBegin)) UnloadSound(resources->fxBegin);
    if (IsSoundValid(resources->fxDeath)) UnloadSound(resources->fxDeath);
    if (IsMusicValid(resources->music)) UnloadMusicStream(resources->music);
    if (resources->wallModel.meshCount > 0) UnloadModel(resources->wallModel);
    if (IsTextureValid(resources->hud)) UnloadTexture(resources->hud);
    if (IsTextureValid(resources->wall)) UnloadTexture(resources->wall);
    if (IsTextureValid(resources->sword)) UnloadTexture(resources->sword);
    if (IsTextureValid(resources->crosshair)) UnloadTexture(resources->crosshair);
}


/* ------------------------------------------------------------------------- */
/* Game flow                                                                 */
/* ------------------------------------------------------------------------- */

static void ResetGame(Game *game)
{
    Player *player = &game->player;
    player->hp = PLAYER_MAX_HP;
    player->energy = PLAYER_MAX_ENERGY;
    player->score = 0;
    player->level = 1;
    player->kills = 0;
    player->attacking = false;
    player->damageTimer = 0.0f;

    SwordAnimation *sword = &game->sword;
    sword->frameRec = (Rectangle){
        0.0f, 0.0f,
        (float)game->resources.sword.width / SWORD_FRAMES_PER_LINE,
        (float)game->resources.sword.height / SWORD_LINES
    };
    sword->position = (Vector2){ SWORD_IDLE_X, 0.0f };
    sword->currentFrame = 0;
    sword->frameCounter = 0;

    game->camera.position = CAMERA_START_POSITION;
    game->camera.target = CAMERA_START_TARGET;

    // The memory block may be bigger from the last run; only the first
    // START_ENEMIES enemies are used again
    game->enemyCount = START_ENEMIES;
    for (int i = 0; i < game->enemyCount; i++)
    {
        SpawnEnemy(&game->enemies[i]);
    }

    game->isNewBest = false;
    game->messageTimer = 0.0f;
    game->message[0] = '\0';
}

static void UpdateNameInput(Game *game)
{
    char *name = game->player.name;
    int length = (int)strlen(name);

    int key = GetCharPressed();
    while (key > 0)
    {
        // ';' is not accepted because it separates the fields in the score file
        bool validChar = isalnum(key) || key == '_' || key == '-' || (key == ' ' && length > 0);
        if (validChar && length < MAX_NAME_LENGTH - 1)
        {
            name[length] = (char)key;
            length++;
            name[length] = '\0';
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && length > 0)
    {
        name[length - 1] = '\0';
    }

    if (IsKeyPressed(KEY_ENTER) && length > 0)
    {
        int index = FindScore(&game->scores, name);
        if (index == SCORE_NOT_FOUND)
        {
            snprintf(game->message, MESSAGE_LENGTH, "No record found for %s. Good luck!", name);
        }
        else
        {
            snprintf(game->message, MESSAGE_LENGTH, "Welcome back, %s! Your best: %d",
                     name, game->scores.entries[index].score);
        }
        game->messageTimer = WELCOME_MESSAGE_TIME;
        StartGame(game);
    }
}

static void StartGame(Game *game)
{
    game->state = STATE_PLAYING;
    DisableCursor();                    // Capture mouse for first person look
    PlaySound(game->resources.fxBegin);
    if (IsMusicValid(game->resources.music)) PlayMusicStream(game->resources.music);
}

static void EndGame(Game *game)
{
    game->state = STATE_GAME_OVER;
    game->player.hp = 0;
    if (IsMusicValid(game->resources.music)) StopMusicStream(game->resources.music);
    PlaySound(game->resources.fxDeath);

    game->message[0] = '\0';
    if (!SubmitScore(&game->scores, game->player.name, game->player.score, &game->isNewBest))
    {
        snprintf(game->message, MESSAGE_LENGTH, "Error: not enough memory to store the score.");
    }
    else if (!SaveScores(&game->scores, SCORE_FILE_PATH))
    {
        snprintf(game->message, MESSAGE_LENGTH, "Error: could not save \"%s\".", SCORE_FILE_PATH);
    }
}

static void UpdatePlaying(Game *game)
{
    Camera *camera = &game->camera;
    Vector3 oldPosition = camera->position;
    Vector3 oldTarget = camera->target;

    UpdateCamera(camera, CAMERA_FIRST_PERSON);
    UpdatePlayerMovement(game);
    KeepPlayerInsideArena(camera, oldPosition, oldTarget);

    BoundingBox attackRange = {
        { camera->target.x - 0.5f, camera->target.y - 1.0f, camera->target.z - 0.5f },
        { camera->target.x + 0.5f, camera->target.y + 1.5f, camera->target.z + 0.5f }
    };
    BoundingBox playerBox = {
        { camera->position.x - 1.0f, camera->position.y - 1.5f, camera->position.z - 1.0f },
        { camera->position.x + 1.0f, camera->position.y + 0.5f, camera->position.z + 1.0f }
    };

    UpdateEnemies(game, playerBox, attackRange);
    UpdateAttack(game);
    UpdateSword(&game->sword, &game->player, *camera);

    if (game->messageTimer > 0.0f)
    {
        game->messageTimer -= GetFrameTime();
    }

    if (game->player.hp <= 0)
    {
        EndGame(game);
    }
}


/* ------------------------------------------------------------------------- */
/* Player                                                                    */
/* ------------------------------------------------------------------------- */

static void UpdatePlayerMovement(Game *game)
{
    Player *player = &game->player;
    bool moving = IsKeyDown(KEY_W) || IsKeyDown(KEY_A) || IsKeyDown(KEY_S) || IsKeyDown(KEY_D);
    bool sprinting = IsKeyDown(KEY_SPACE) && moving && player->energy > 0;

    if (sprinting)
    {
        // Extra movement step on top of the normal camera movement
        float step = SPRINT_SPEED * GetFrameTime();
        Vector3 move = {
            (IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * step,
            (IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * step,
            0.0f
        };
        UpdateCameraPro(&game->camera, move, (Vector3){ 0 }, 0.0f);
        player->energy--;
    }
    else if (player->energy < PLAYER_MAX_ENERGY)
    {
        player->energy++;
    }
}

static void UpdateAttack(Game *game)
{
    Player *player = &game->player;
    SwordAnimation *sword = &game->sword;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !player->attacking &&
        player->energy >= ATTACK_ENERGY_COST)
    {
        PlaySound(game->resources.fxSlash);
        player->attacking = true;
        player->energy -= ATTACK_ENERGY_COST;
        sword->currentFrame = 0;
        sword->frameCounter = 0;
    }

    if (!player->attacking)
    {
        return;
    }

    sword->frameCounter++;
    if (sword->frameCounter >= SWORD_FRAME_DELAY)
    {
        sword->frameCounter = 0;
        sword->currentFrame++;
        if (sword->currentFrame >= SWORD_FRAMES_PER_LINE)
        {
            sword->currentFrame = 0;
            player->attacking = false;
        }
    }
}

static void UpdateSword(SwordAnimation *sword, const Player *player, Camera camera)
{
    if (player->attacking)
    {
        sword->frameRec.x = sword->frameRec.width * sword->currentFrame;
        sword->frameRec.y = sword->frameRec.height;    // Attack line
        sword->position = (Vector2){ SWORD_ATTACK_X, SWORD_ATTACK_Y };
        return;
    }

    sword->frameRec.x = 0.0f;
    sword->frameRec.y = 0.0f;                           // Idle line

    // The idle sword follows the vertical look direction
    sword->position.x = SWORD_IDLE_X;
    sword->position.y = 50.0f * camera.target.y;
    if (camera.target.y <= 2.5f) sword->position.y += 30.0f;
    if (camera.target.y <= 1.5f) sword->position.y += 25.0f;
}

static void KeepPlayerInsideArena(Camera *camera, Vector3 oldPosition, Vector3 oldTarget)
{
    bool outsideX = camera->position.x <= -ARENA_LIMIT || camera->position.x >= ARENA_LIMIT;
    bool outsideZ = camera->position.z <= -ARENA_LIMIT || camera->position.z >= ARENA_LIMIT;

    if (outsideX || outsideZ)
    {
        camera->position = oldPosition;
        camera->target = oldTarget;
    }
}


/* ------------------------------------------------------------------------- */
/* Enemies                                                                   */
/* ------------------------------------------------------------------------- */

static void SpawnEnemy(Enemy *enemy)
{
    enemy->position.x = (float)RandomRange(-SPAWN_AREA / 2, SPAWN_AREA / 2 - 1);
    enemy->position.y = ENEMY_SPAWN_Y;
    enemy->position.z = (float)RandomRange(-SPAWN_AREA / 2, SPAWN_AREA / 2 - 1);
    enemy->bounds = GetEnemyBounds(enemy->position);
    enemy->active = true;
}

// Grows the enemy array by one using realloc
static bool AddEnemy(Game *game)
{
    int newCount = game->enemyCount + 1;
    Enemy *grown = realloc(game->enemies, newCount * sizeof(Enemy));

    if (grown == NULL)
    {
        fprintf(stderr, "ERROR: could not allocate memory for a new enemy.\n");
        return false;
    }

    game->enemies = grown;
    game->enemyCount = newCount;
    SpawnEnemy(&game->enemies[newCount - 1]);
    return true;
}

static void UpdateEnemies(Game *game, BoundingBox playerBox, BoundingBox attackRange)
{
    Player *player = &game->player;
    float delta = GetFrameTime();
    bool spawnNewEnemy = false;

    player->damageTimer += delta;

    for (int i = 0; i < game->enemyCount; i++)
    {
        Enemy *enemy = &game->enemies[i];

        if (!enemy->active)
        {
            SpawnEnemy(enemy);
            continue;
        }

        if (!IsEnemyRisen(*enemy))
        {
            // Still climbing out of the ground: harmless and cannot be hit
            enemy->position.y += ENEMY_RISE_SPEED * delta;
            continue;
        }

        MoveEnemyTowards(enemy, game->camera.position, delta);
        enemy->bounds = GetEnemyBounds(enemy->position);

        // Enemy attacks the player
        if (CheckCollisionBoxes(playerBox, enemy->bounds) && player->damageTimer >= DAMAGE_INTERVAL)
        {
            int maxDamage = (player->level < MAX_DAMAGE_PER_HIT) ? player->level : MAX_DAMAGE_PER_HIT;
            player->hp -= RandomRange(1, maxDamage);
            player->damageTimer = 0.0f;
        }

        // Player attacks the enemy
        if (player->attacking && CheckCollisionBoxes(attackRange, enemy->bounds))
        {
            player->score += SCORE_PER_KILL;
            player->level++;
            player->kills++;
            enemy->active = false;

            if (player->kills % KILLS_PER_NEW_ENEMY == 0 && game->enemyCount < MAX_ENEMIES)
            {
                spawnNewEnemy = true;
            }
        }
    }

    // Done after the loop because realloc may move the array
    if (spawnNewEnemy)
    {
        AddEnemy(game);
    }

    if (player->hp < 0)
    {
        player->hp = 0;
    }
}

// Follows the target on the ground plane, stopping at ENEMY_STOP_DISTANCE
static void MoveEnemyTowards(Enemy *enemy, Vector3 target, float delta)
{
    float step = ENEMY_SPEED * delta;
    float dx = target.x - enemy->position.x;
    float dz = target.z - enemy->position.z;

    if (dx > ENEMY_STOP_DISTANCE) enemy->position.x += step;
    else if (dx < -ENEMY_STOP_DISTANCE) enemy->position.x -= step;

    if (dz > ENEMY_STOP_DISTANCE) enemy->position.z += step;
    else if (dz < -ENEMY_STOP_DISTANCE) enemy->position.z -= step;
}

static bool IsEnemyRisen(Enemy enemy)
{
    return enemy.position.y >= ENEMY_RISEN_Y;
}

static BoundingBox GetEnemyBounds(Vector3 position)
{
    return (BoundingBox){
        { position.x - ENEMY_REACH, 0.0f, position.z - ENEMY_REACH },
        { position.x + ENEMY_REACH, ENEMY_REACH, position.z + ENEMY_REACH }
    };
}


/* ------------------------------------------------------------------------- */
/* Drawing                                                                   */
/* ------------------------------------------------------------------------- */

static void DrawNameScreen(const Game *game)
{
    DrawCenteredText(WINDOW_TITLE, 80, 40, GREEN);
    DrawCenteredText("Enter your name:", 170, 20, RAYWHITE);

    Rectangle box = { SCREEN_WIDTH / 2.0f - 150.0f, 200.0f, 300.0f, 40.0f };
    DrawRectangleLinesEx(box, 2.0f, RAYWHITE);

    // Blinking cursor after the typed name
    bool showCursor = ((int)(GetTime() * 2.0) % 2) == 0;
    const char *text = TextFormat("%s%s", game->player.name, showCursor ? "_" : "");
    DrawText(text, (int)box.x + 10, (int)box.y + 10, 20, YELLOW);

    DrawCenteredText("Press ENTER to start", 260, 20, GRAY);
    DrawCenteredText("WASD: move   MOUSE: look   LEFT CLICK: attack   SPACE: sprint", 360, 10, GRAY);
}

static void DrawPlaying(const Game *game)
{
    const GameResources *resources = &game->resources;
    const Player *player = &game->player;

    BeginMode3D(game->camera);
        DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2){ GROUND_SIZE, GROUND_SIZE }, BROWN);
        DrawWalls(resources->wallModel, WALL_TRANSFORMS, WALL_COUNT);
        DrawEnemies(game->enemies, game->enemyCount);
    EndMode3D();

    DrawTextureRec(resources->sword, game->sword.frameRec, game->sword.position, WHITE);
    DrawText(TextFormat("%04i", player->score), 20, 380, 40, GREEN);
    DrawText(TextFormat("%03i", player->energy), 580, 380, 40, BLUE);
    DrawText(TextFormat("%03i", player->hp), 720, 380, 40, RED);
    DrawTexture(resources->crosshair, (SCREEN_WIDTH - resources->crosshair.width) / 2,
                (SCREEN_HEIGHT - resources->crosshair.height) / 2, WHITE);
    DrawTexture(resources->hud, 0, 0, WHITE);

    if (game->messageTimer > 0.0f)
    {
        DrawCenteredText(game->message, 30, 20, YELLOW);
    }
}

static void DrawGameOver(const Game *game)
{
    const Player *player = &game->player;

    DrawCenteredText("YOU ARE DEAD!", 50, 30, RED);
    DrawCenteredText(TextFormat("%s - Score: %04i", player->name, player->score), 95, 20, GREEN);

    if (game->isNewBest)
    {
        DrawCenteredText("NEW PERSONAL BEST!", 125, 20, GOLD);
    }
    else
    {
        int index = FindScore(&game->scores, player->name);
        if (index != SCORE_NOT_FOUND)
        {
            DrawCenteredText(TextFormat("Your best: %04i", game->scores.entries[index].score), 125, 20, GRAY);
        }
    }

    DrawCenteredText("TOP SCORES", 170, 20, RAYWHITE);
    if (game->scores.count == 0)
    {
        DrawCenteredText("No scores saved yet.", 200, 20, GRAY);
    }
    for (int i = 0; i < game->scores.count && i < LEADERBOARD_SIZE; i++)
    {
        const ScoreEntry *entry = &game->scores.entries[i];
        Color color = (strcmp(entry->name, player->name) == 0) ? YELLOW : LIGHTGRAY;
        DrawCenteredText(TextFormat("%d. %-15s %04i", i + 1, entry->name, entry->score), 200 + i * 24, 20, color);
    }

    if (game->message[0] != '\0')
    {
        DrawCenteredText(game->message, 340, 20, ORANGE);
    }
    DrawCenteredText("PRESS SPACE TO RETRY!", 390, 20, RAYWHITE);
}

static void DrawWalls(Model wallModel, const float walls[][4], int count)
{
    Vector3 rotationAxis = { 0.0f, 1.0f, 0.0f };
    Vector3 scale = { 1.0f, 1.0f, 1.0f };

    for (int i = 0; i < count; i++)
    {
        Vector3 position = { walls[i][0], walls[i][1], walls[i][2] };
        DrawModelEx(wallModel, position, rotationAxis, walls[i][3], scale, WHITE);
    }
}

static void DrawEnemies(const Enemy enemies[], int count)
{
    for (int i = 0; i < count; i++)
    {
        DrawCube(enemies[i].position, ENEMY_SIZE, ENEMY_SIZE, ENEMY_SIZE, DARKGREEN);
    }
}

static void DrawCenteredText(const char text[], int y, int fontSize, Color color)
{
    DrawText(text, (SCREEN_WIDTH - MeasureText(text, fontSize)) / 2, y, fontSize, color);
}


/* ------------------------------------------------------------------------- */
/* Utilities                                                                 */
/* ------------------------------------------------------------------------- */

// Random integer in [min, max]
static int RandomRange(int min, int max)
{
    return min + rand() % (max - min + 1);
}
