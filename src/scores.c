/*
Author: Moisés Bryan Carneiro Roja

Score table module implementation.
*/

#include "scores.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_BUFFER_SIZE 64

static bool GrowScoreTable(ScoreTable *table);
static void SortScores(ScoreTable *table);
static int CompareScores(const void *a, const void *b);

bool InitScoreTable(ScoreTable *table)
{
    table->count = 0;
    table->capacity = SCORE_TABLE_START_SIZE;
    table->entries = malloc(table->capacity * sizeof(ScoreEntry));

    if (table->entries == NULL)
    {
        fprintf(stderr, "ERROR: could not allocate memory for the score table.\n");
        table->capacity = 0;
        return false;
    }
    return true;
}

void FreeScoreTable(ScoreTable *table)
{
    free(table->entries);
    table->entries = NULL;
    table->count = 0;
    table->capacity = 0;
}

bool LoadScores(ScoreTable *table, const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        // Not an error on the first run: the file is created when a score is saved
        printf("INFO: score file \"%s\" not found, a new one will be created.\n", path);
        return false;
    }

    char line[LINE_BUFFER_SIZE];
    char name[MAX_NAME_LENGTH];
    int score;
    int lineNumber = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        lineNumber++;
        if (sscanf(line, "%15[^;];%d", name, &score) != 2)
        {
            fprintf(stderr, "WARNING: ignoring invalid line %d in \"%s\".\n", lineNumber, path);
            continue;
        }

        bool isNewBest;
        if (!SubmitScore(table, name, score, &isNewBest))
        {
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}

bool SaveScores(const ScoreTable *table, const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL)
    {
        fprintf(stderr, "ERROR: could not open \"%s\" for writing.\n", path);
        return false;
    }

    for (int i = 0; i < table->count; i++)
    {
        const ScoreEntry *entry = &table->entries[i];
        fprintf(file, "%s;%d\n", entry->name, entry->score);
    }

    fclose(file);
    return true;
}

int FindScore(const ScoreTable *table, const char name[])
{
    for (int i = 0; i < table->count; i++)
    {
        if (strcmp(table->entries[i].name, name) == 0)
        {
            return i;
        }
    }
    return SCORE_NOT_FOUND;
}

bool SubmitScore(ScoreTable *table, const char name[], int score, bool *isNewBest)
{
    *isNewBest = false;
    int index = FindScore(table, name);

    if (index != SCORE_NOT_FOUND)
    {
        ScoreEntry *entry = &table->entries[index];
        if (score > entry->score)
        {
            entry->score = score;
            *isNewBest = true;
            SortScores(table);
        }
        return true;
    }

    if (table->count == table->capacity && !GrowScoreTable(table))
    {
        return false;
    }

    ScoreEntry *entry = &table->entries[table->count];
    strncpy(entry->name, name, MAX_NAME_LENGTH - 1);
    entry->name[MAX_NAME_LENGTH - 1] = '\0';
    entry->score = score;
    table->count++;
    *isNewBest = true;
    SortScores(table);
    return true;
}

// Doubles the capacity of the table
static bool GrowScoreTable(ScoreTable *table)
{
    int newCapacity = (table->capacity > 0) ? table->capacity * 2 : SCORE_TABLE_START_SIZE;
    ScoreEntry *grown = realloc(table->entries, newCapacity * sizeof(ScoreEntry));

    if (grown == NULL)
    {
        fprintf(stderr, "ERROR: could not allocate memory to grow the score table.\n");
        return false;
    }

    table->entries = grown;
    table->capacity = newCapacity;
    return true;
}

static void SortScores(ScoreTable *table)
{
    qsort(table->entries, table->count, sizeof(ScoreEntry), CompareScores);
}

// Highest score first
static int CompareScores(const void *a, const void *b)
{
    const ScoreEntry *first = a;
    const ScoreEntry *second = b;
    return second->score - first->score;
}
