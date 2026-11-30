/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Starfield background module
*
**********************************************************************************************/

#ifndef GALAGA_STARFIELD_H
#define GALAGA_STARFIELD_H

#include "raylib.h"

void InitStarfield(int width, int height);
void UpdateStarfield(float dt, float speedMultiplier);
void DrawStarfield(void);

#endif // GALAGA_STARFIELD_H
