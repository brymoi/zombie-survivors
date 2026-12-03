/*
Author: Moisés Bryan Carneiro Roja

Game module: types, constants and the public game functions.
*/

#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "scores.h"

// Window
#define SCREEN_WIDTH            800
#define SCREEN_HEIGHT           450
#define WINDOW_TITLE            "Zombie Survivors"
#define TARGET_FPS              60

// Player
#define PLAYER_MAX_HP           100
#define PLAYER_MAX_ENERGY       100
#define ATTACK_ENERGY_COST      30
#define SPRINT_SPEED            5.4f    // Extra units per second while sprinting
#define DAMAGE_INTERVAL         0.5f    // Seconds between enemy hits
#define MAX_DAMAGE_PER_HIT      10
#define SCORE_PER_KILL          100

// Enemies
#define START_ENEMIES           4
#define MAX_ENEMIES             10
#define KILLS_PER_NEW_ENEMY     5
#define ENEMY_SIZE              2.0f
#define ENEMY_REACH             2.5f    // Half size of the enemy damage area
#define ENEMY_SPEED             2.4f    // Units per second
#define ENEMY_RISE_SPEED        0.6f    // Units per second while leaving the ground
#define ENEMY_SPAWN_Y           -1.5f
#define ENEMY_RISEN_Y           1.0f
#define ENEMY_STOP_DISTANCE     3.0f
#define SPAWN_AREA              32      // Enemies spawn in [-SPAWN_AREA/2, SPAWN_AREA/2)

// Arena
#define ARENA_LIMIT             15.0f
#define GROUND_SIZE             33.5f
#define WALL_COUNT              12
#define WALL_WIDTH              12.0f
#define WALL_HEIGHT             5.0f

// Sword sprite sheet (4 frames per line, line 0 = idle, line 1 = attack)
#define SWORD_FRAMES_PER_LINE   4
#define SWORD_LINES             2
#define SWORD_FRAME_DELAY       3       // Game frames per animation frame
#define SWORD_IDLE_X            340.0f
#define SWORD_ATTACK_X          240.0f
#define SWORD_ATTACK_Y          145.0f

// Interface
#define WELCOME_MESSAGE_TIME    4.0f
#define MESSAGE_LENGTH          96
#define LEADERBOARD_SIZE        5

typedef enum GameState {
    STATE_ENTER_NAME,
    STATE_PLAYING,
    STATE_GAME_OVER
} GameState;

typedef struct Enemy {
    Vector3 position;
    BoundingBox bounds;
    bool active;
} Enemy;

typedef struct Player {
    char name[MAX_NAME_LENGTH];
    int hp;
    int energy;
    int score;
    int level;
    int kills;
    bool attacking;
    float damageTimer;
} Player;

typedef struct SwordAnimation {
    Rectangle frameRec;
    Vector2 position;
    int currentFrame;
    int frameCounter;
} SwordAnimation;

typedef struct GameResources {
    Texture2D hud;
    Texture2D wall;
    Texture2D sword;
    Texture2D crosshair;
    Model wallModel;
    Sound fxSlash;
    Sound fxBegin;
    Sound fxDeath;
    Music music;
} GameResources;

// The whole game state lives here and is passed around by reference
typedef struct Game {
    GameState state;
    Camera camera;
    Player player;
    SwordAnimation sword;
    GameResources resources;
    Enemy *enemies;             // Dynamic array, grows as the player levels up
    int enemyCount;
    ScoreTable scores;
    bool isNewBest;
    float messageTimer;
    char message[MESSAGE_LENGTH];
} Game;

bool InitGame(Game *game);
void UpdateGame(Game *game);
void DrawGame(const Game *game);
void UnloadGame(Game *game);

#endif // GAME_H
