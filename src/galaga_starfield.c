/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Starfield background module
*
**********************************************************************************************/

#include "galaga_starfield.h"

#include <stdlib.h>

//----------------------------------------------------------------------------------
// Defines and Types
//----------------------------------------------------------------------------------
#define MAX_STARS 96

typedef struct Star
{
    Vector2 position;
    float speed;
    float size;
    float blinkTimer;
    float blinkPeriod;
    Color color;
} Star;

//----------------------------------------------------------------------------------
// Module Variables Definition (local)
//----------------------------------------------------------------------------------
static Star stars[MAX_STARS] = { 0 };
static int fieldWidth = 540;
static int fieldHeight = 760;
static bool starfieldInitialized = false;

static const Color starPalette[6] = {
    { 255, 255, 255, 255 },
    { 110, 190, 255, 255 },
    { 255, 95, 95, 255 },
    { 255, 230, 90, 255 },
    { 160, 255, 170, 255 },
    { 210, 140, 255, 255 }
};

//----------------------------------------------------------------------------------
// Module Functions Definition
//----------------------------------------------------------------------------------
void InitStarfield(int width, int height)
{
    fieldWidth = width;
    fieldHeight = height;

    if (starfieldInitialized) return;

    for (int i = 0; i < MAX_STARS; i++)
    {
        int layer = i%3;
        stars[i].position.x = (float)GetRandomValue(0, fieldWidth - 1);
        stars[i].position.y = (float)GetRandomValue(0, fieldHeight - 1);
        stars[i].speed = 38.0f + (float)layer*46.0f + (float)GetRandomValue(0, 18);
        stars[i].size = (layer == 2)? 3.0f : 2.0f;
        stars[i].blinkPeriod = 0.25f + (float)GetRandomValue(0, 50)*0.02f;
        stars[i].blinkTimer = (float)GetRandomValue(0, 100)*0.01f*stars[i].blinkPeriod;
        stars[i].color = starPalette[GetRandomValue(0, 5)];
    }

    starfieldInitialized = true;
}

void UpdateStarfield(float dt, float speedMultiplier)
{
    if (!starfieldInitialized) return;

    for (int i = 0; i < MAX_STARS; i++)
    {
        stars[i].position.y += stars[i].speed*speedMultiplier*dt;
        if (stars[i].position.y > (float)fieldHeight)
        {
            stars[i].position.y -= (float)fieldHeight;
            stars[i].position.x = (float)GetRandomValue(0, fieldWidth - 1);
        }

        stars[i].blinkTimer += dt;
        if (stars[i].blinkTimer >= stars[i].blinkPeriod)
        {
            stars[i].blinkTimer -= stars[i].blinkPeriod;
        }
    }
}

void DrawStarfield(void)
{
    if (!starfieldInitialized) return;

    for (int i = 0; i < MAX_STARS; i++)
    {
        if (stars[i].blinkTimer < stars[i].blinkPeriod*0.72f)
        {
            DrawRectangle((int)stars[i].position.x, (int)stars[i].position.y,
                          (int)stars[i].size, (int)stars[i].size, stars[i].color);
        }
    }
}
