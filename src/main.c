/*
Author: Moisés Bryan Carneiro Roja

Zombie Survivors - first person survival game made with raylib.
Kill the enemies that rise from the ground before they kill you.
*/

#include <stdio.h>
#include "game.h"

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(TARGET_FPS);

    Game game = { 0 };
    if (!InitGame(&game))
    {
        fprintf(stderr, "ERROR: the game could not be started.\n");
        UnloadGame(&game);
        CloseAudioDevice();
        CloseWindow();
        return 1;
    }

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        UpdateGame(&game);
        DrawGame(&game);
    }

    UnloadGame(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
