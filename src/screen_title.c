/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Title Screen Functions Definitions (Init, Update, Draw, Unload)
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
static void DrawCenteredText(const char *text, int y, int fontSize, Color color)
{
    Vector2 size = MeasureTextEx(font, text, (float)fontSize, GAME_FONT_SPACING);
    DrawTextEx(font, text, (Vector2){ (GetScreenWidth() - size.x)/2.0f, (float)y }, (float)fontSize, GAME_FONT_SPACING, color);
}

static void DrawLegendRow(Texture2D tex, int y, const char *label, const char *points, Color color)
{
    Rectangle src = { 0.0f, 0.0f, 16.0f, 16.0f };
    Rectangle dst = { 130.0f, (float)y - 4.0f, 32.0f, 32.0f };
    Vector2 origin = { 0.0f, 0.0f };
    DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);

    DrawTextEx(font, label, (Vector2){ 180.0f, (float)(y + 2) }, 20.0f, GAME_FONT_SPACING, color);
    DrawTextEx(font, points, (Vector2){ 330.0f, (float)(y + 2) }, 20.0f, GAME_FONT_SPACING, YELLOW);
}

//----------------------------------------------------------------------------------
// Title Screen Functions Definition
//----------------------------------------------------------------------------------
void InitTitleScreen(void)
{
    framesCounter = 0;
    finishScreen = 0;
}

void UpdateTitleScreen(void)
{
    float dt = GetFrameTime();
    framesCounter++;

    UpdateStarfield(dt, 1.0f);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsGestureDetected(GESTURE_TAP))
    {
        finishScreen = 2;
        PlaySound(galagaAssets.sfxStageStart);
    }
}

void DrawTitleScreen(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 6, 8, 18, 255 });
    DrawStarfield();

    // Top score header
    DrawTextEx(font, "1UP", (Vector2){ 48.0f, 22.0f }, 20.0f, GAME_FONT_SPACING, RED);
    DrawTextEx(font, TextFormat("%06d", gameScore), (Vector2){ 36.0f, 46.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawCenteredText("HIGH SCORE", 22, 20, RED);
    DrawCenteredText(TextFormat("%06d", gameHighScore), 46, 22, WHITE);

    // Title Banner
    DrawCenteredText("RAYLABA", 130, 68, (Color){ 64, 212, 255, 255 });
    DrawCenteredText("ARCADE GALAGA CLONE", 205, 20, YELLOW);

    // Enemy Score Legend
    DrawCenteredText("- SCORE ADVANCE TABLE -", 275, 20, WHITE);
    int animFrame = (framesCounter/18)%2;
    DrawLegendRow(galagaAssets.bossHealthySprites[animFrame], 325, "BOSS GALAGA", "150 / 400", GREEN);
    DrawLegendRow(galagaAssets.butterflySprites[animFrame], 375, "BUTTERFLY", " 80 / 160", (Color){ 255, 95, 95, 255 });
    DrawLegendRow(galagaAssets.beeSprites[animFrame], 425, "BEE", " 50 / 100", YELLOW);

    // Controls
    DrawCenteredText("MOVE: ARROWS or WASD", 515, 18, LIGHTGRAY);
    DrawCenteredText("FIRE: SPACE or Z     PAUSE: P", 545, 18, LIGHTGRAY);

    // Blinking Start Prompt
    if ((framesCounter/28)%2 == 0)
    {
        DrawCenteredText("PRESS ENTER OR SPACE TO START", 635, 22, SKYBLUE);
    }

    DrawCenteredText("RAYLIB C99 MVP", 710, 16, DARKGRAY);
}

void UnloadTitleScreen(void)
{
}

int FinishTitleScreen(void)
{
    return finishScreen;
}
