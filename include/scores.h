/*
Author: Moisés Bryan Carneiro Roja

Score table module: keeps the best score of each player, loads it from and
saves it to a text file.
*/

#ifndef SCORES_H
#define SCORES_H

#include <stdbool.h>

#define MAX_NAME_LENGTH         16      // Including the '\0' terminator
#define SCORE_FILE_PATH         "data/highscores.txt"
#define SCORE_TABLE_START_SIZE  8
#define SCORE_NOT_FOUND         -1

// One line of the score file: "<name>;<score>"
typedef struct ScoreEntry {
    char name[MAX_NAME_LENGTH];
    int score;
} ScoreEntry;

// Dynamic array of entries, always kept sorted from highest to lowest score
typedef struct ScoreTable {
    ScoreEntry *entries;
    int count;
    int capacity;
} ScoreTable;

bool InitScoreTable(ScoreTable *table);
void FreeScoreTable(ScoreTable *table);

bool LoadScores(ScoreTable *table, const char *path);
bool SaveScores(const ScoreTable *table, const char *path);

// Returns the index of the player's entry or SCORE_NOT_FOUND
int FindScore(const ScoreTable *table, const char name[]);

// Inserts a new player or updates the existing entry if the new score is higher.
// Sets *isNewBest to true when the stored score changed.
bool SubmitScore(ScoreTable *table, const char name[], int score, bool *isNewBest);

#endif // SCORES_H
