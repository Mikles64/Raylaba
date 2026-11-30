/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Procedural pixel-art sprites and retro arcade SFX
*
**********************************************************************************************/

#ifndef GALAGA_ASSETS_H
#define GALAGA_ASSETS_H

#include "raylib.h"

typedef struct GalagaAssets
{
    Texture2D playerSprite;
    Texture2D beeSprites[2];
    Texture2D butterflySprites[2];
    Texture2D bossHealthySprites[2];
    Texture2D bossDamagedSprites[2];

    Sound sfxShoot;
    Sound sfxEnemyHit;
    Sound sfxEnemyDestroy;
    Sound sfxPlayerDestroy;
    Sound sfxDive;
    Sound sfxStageStart;

    bool loaded;
} GalagaAssets;

extern GalagaAssets galagaAssets;

void InitGalagaAssets(void);
void UnloadGalagaAssets(void);

#endif // GALAGA_ASSETS_H
