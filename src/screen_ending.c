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
    Vector2 size = MeasureTextEx(font, text, (float)fontSize, GAME_FONT_SPACING);
    DrawTextEx(font, text, (Vector2){ (GetScreenWidth() - size.x)/2.0f, (float)y }, (float)fontSize, GAME_FONT_SPACING, color);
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

    DrawTextEx(font, "FINAL SCORE", (Vector2){ 110.0f, 290.0f }, 22.0f, GAME_FONT_SPACING, SKYBLUE);
    DrawTextEx(font, TextFormat("%06d", gameScore), (Vector2){ 340.0f, 290.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawTextEx(font, "HIGH SCORE", (Vector2){ 110.0f, 335.0f }, 22.0f, GAME_FONT_SPACING, SKYBLUE);
    DrawTextEx(font, TextFormat("%06d", gameHighScore), (Vector2){ 340.0f, 335.0f }, 22.0f, GAME_FONT_SPACING, YELLOW);

    DrawTextEx(font, "STAGE REACHED", (Vector2){ 110.0f, 380.0f }, 22.0f, GAME_FONT_SPACING, SKYBLUE);
    DrawTextEx(font, TextFormat("%02d", gameStage), (Vector2){ 340.0f, 380.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawTextEx(font, "SHOTS FIRED", (Vector2){ 110.0f, 440.0f }, 22.0f, GAME_FONT_SPACING, LIGHTGRAY);
    DrawTextEx(font, TextFormat("%d", gameShotsFired), (Vector2){ 340.0f, 440.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawTextEx(font, "NUMBER OF HITS", (Vector2){ 110.0f, 485.0f }, 22.0f, GAME_FONT_SPACING, LIGHTGRAY);
    DrawTextEx(font, TextFormat("%d", gameShotsHit), (Vector2){ 340.0f, 485.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawTextEx(font, "HIT-MISS RATIO", (Vector2){ 110.0f, 530.0f }, 22.0f, GAME_FONT_SPACING, LIGHTGRAY);
    DrawTextEx(font, TextFormat("%.1f %%", hitRatio), (Vector2){ 340.0f, 530.0f }, 22.0f, GAME_FONT_SPACING, GREEN);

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
