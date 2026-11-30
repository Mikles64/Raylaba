/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Ending Screen Functions Definitions (Init, Update, Draw, Unload)
*
**********************************************************************************************/

#include "raylib.h"
#include "screens.h"
#include "galaga_assets.h"
#include "galaga_starfield.h"

//----------------------------------------------------------------------------------
// Module Variables Definition (local)
//----------------------------------------------------------------------------------
static int framesCounter = 0;
static int finishScreen = 0;

//----------------------------------------------------------------------------------
// Internal Helpers
//----------------------------------------------------------------------------------
static void DrawCenteredResultText(const char *text, int y, int fontSize, Color color)
{
    int textWidth = MeasureText(text, fontSize);
    DrawText(text, (GetScreenWidth() - textWidth)/2, y, fontSize, color);
}

//----------------------------------------------------------------------------------
// Ending Screen Functions Definition
//----------------------------------------------------------------------------------
void InitEndingScreen(void)
{
    framesCounter = 0;
    finishScreen = 0;
}

void UpdateEndingScreen(void)
{
    float dt = GetFrameTime();
    framesCounter++;

    UpdateStarfield(dt, 0.7f);

    if (IsKeyPressed(KEY_ENTER) || IsGestureDetected(GESTURE_TAP))
    {
        finishScreen = 2;   // Play again immediately
        PlaySound(galagaAssets.sfxStageStart);
    }
    else if (IsKeyPressed(KEY_SPACE))
    {
        finishScreen = 1;   // Return to TITLE
        PlaySound(fxCoin);
    }
}

void DrawEndingScreen(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 6, 8, 18, 255 });
    DrawStarfield();

    DrawCenteredResultText("GAME OVER", 120, 56, RED);

    DrawCenteredResultText("- RESULTS -", 220, 26, YELLOW);

    float hitRatio = 0.0f;
    if (gameShotsFired > 0) hitRatio = ((float)gameShotsHit/(float)gameShotsFired)*100.0f;

    DrawText("FINAL SCORE", 110, 290, 22, SKYBLUE);
    DrawText(TextFormat("%06d", gameScore), 340, 290, 22, WHITE);

    DrawText("HIGH SCORE", 110, 335, 22, SKYBLUE);
    DrawText(TextFormat("%06d", gameHighScore), 340, 335, 22, YELLOW);

    DrawText("STAGE REACHED", 110, 380, 22, SKYBLUE);
    DrawText(TextFormat("%02d", gameStage), 340, 380, 22, WHITE);

    DrawText("SHOTS FIRED", 110, 440, 22, LIGHTGRAY);
    DrawText(TextFormat("%d", gameShotsFired), 340, 440, 22, WHITE);

    DrawText("NUMBER OF HITS", 110, 485, 22, LIGHTGRAY);
    DrawText(TextFormat("%d", gameShotsHit), 340, 485, 22, WHITE);

    DrawText("HIT-MISS RATIO", 110, 530, 22, LIGHTGRAY);
    DrawText(TextFormat("%.1f %%", hitRatio), 340, 530, 22, GREEN);

    if ((framesCounter/28)%2 == 0)
    {
        DrawCenteredResultText("PRESS ENTER TO PLAY AGAIN", 625, 22, SKYBLUE);
    }
    DrawCenteredResultText("PRESS SPACE FOR TITLE SCREEN", 670, 18, LIGHTGRAY);
}

void UnloadEndingScreen(void)
{
}

int FinishEndingScreen(void)
{
    return finishScreen;
}
