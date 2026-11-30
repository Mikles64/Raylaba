/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Procedural pixel-art sprites and retro arcade SFX
*
**********************************************************************************************/

#include "galaga_assets.h"

#include <math.h>
#include <stdlib.h>

#ifndef PI
    #define PI 3.14159265358979323846f
#endif

//----------------------------------------------------------------------------------
// Global Variables Definition
//----------------------------------------------------------------------------------
GalagaAssets galagaAssets = { 0 };

//----------------------------------------------------------------------------------
// Pixel-art 16x16 Sprite Definitions
// Legend:
// '.' = transparent, 'W' = white, 'R' = red, 'B' = blue, 'C' = cyan,
// 'Y' = yellow, 'G' = green, 'D' = dark green, 'O' = orange
//----------------------------------------------------------------------------------
static const char *playerGrid[16] = {
    ".......WW.......",
    ".......WW.......",
    "......WWWW......",
    "......WWWW......",
    ".....WWBBWW.....",
    "...R.WWBBWW.R...",
    "...R.WWWWWW.R...",
    "...RWWWWWWWWR...",
    ".R.WWWRWWWRWW.R.",
    ".RWWWWWWWWWWWWR.",
    "RRWWWBWWWWBWWWRR",
    "RRRRWWWWWWWWRRRR",
    "RR.RWWWWWWWWR.RR",
    "R..R.WW..WW.R..R",
    ".....R....R.....",
    "................"
};

static const char *beeGrid0[16] = {
    "................",
    ".....Y....Y.....",
    "......Y..Y......",
    "....CCRRRRCC....",
    "...CCYYYYYYCC...",
    "..CCCYYBBYYCCC..",
    ".CCCCYYYYYYCCCC.",
    "..CC.BBBBBB.CC..",
    ".....YYYYYY.....",
    "....BBBBBBBB....",
    "....YYYYYYYY....",
    ".....BBBBBB.....",
    "......YYYY......",
    ".......YY.......",
    "................",
    "................"
};

static const char *beeGrid1[16] = {
    "................",
    ".....Y....Y.....",
    "......Y..Y......",
    "......RRRR......",
    ".....YYYYYY.....",
    "....CYYBBYYC....",
    "...CCYYYYYYCC...",
    "..CCCBBBBBBCCC..",
    "..CCCYYYYYYCCC..",
    "...CCBBBBBBCC...",
    "....YYYYYYYY....",
    ".....BBBBBB.....",
    "......YYYY......",
    ".......YY.......",
    "................",
    "................"
};

static const char *butterflyGrid0[16] = {
    "................",
    "...RR......RR...",
    "..RRRR....RRRR..",
    ".RRCCRR..RRCCRR.",
    ".RRRRRRYYRRRRRR.",
    ".RRRRRYYYYRRRRR.",
    "..RRRRBBBBYYYY..",
    "...RRRWWWWWRR...",
    "..RRRRBBBBYYYY..",
    ".RRRRRYYYYRRRRR.",
    ".RRCCRRRRRRCCRR.",
    "..RRR......RRR..",
    "...R........R...",
    "................",
    "................",
    "................"
};

static const char *butterflyGrid1[16] = {
    "................",
    "................",
    "....RR....RR....",
    "...RRRR..RRRR...",
    "...RCCRYYRCCR...",
    "...RRRRYYRRRR...",
    "...RRRBBBBYYY...",
    "...RRRWWWWWRR...",
    "...RRRBBBBYYY...",
    "...RRRRYYRRRR...",
    "...RCCRRRRCCR...",
    "....RR....RR....",
    "................",
    "................",
    "................",
    "................"
};

static const char *bossHealthyGrid0[16] = {
    "......GGGG......",
    "....GGGGGGGG....",
    "...GGGGGGGGGG...",
    "..GGGYYGGYYGGG..",
    "..GGGRRGGGRRGG..",
    ".GGGGGGGGGGGGGG.",
    "GGGGGGGGGGGGGGGG",
    "GGDGGGGYYGGGGDGG",
    "GGDGGYYYYYYGGDGG",
    "GGGGGGYYYYGGGGGG",
    ".GGGGGGGGGGGGGG.",
    "..GG.GGGGGG.GG..",
    "..G..GG..GG..G..",
    ".....G....G.....",
    "................",
    "................"
};

static const char *bossHealthyGrid1[16] = {
    "......GGGG......",
    "....GGGGGGGG....",
    "...GGGGGGGGGG...",
    "..GGGYYGGYYGGG..",
    "..GGGRRGGGRRGG..",
    ".GGGGGGGGGGGGGG.",
    ".GGGGGGGGGGGGGG.",
    "GGDGGGGYYGGGGDGG",
    "GGDGGYYYYYYGGDGG",
    "GGGGGGYYYYGGGGGG",
    ".GGGGGGGGGGGGGG.",
    "...GGGGGGGGGG...",
    "...G.GG..GG.G...",
    ".....G....G.....",
    "................",
    "................"
};

static const char *bossDamagedGrid0[16] = {
    "......CCCC......",
    "....CCCCCCCC....",
    "...CCCCCCCCCC...",
    "..CCCYYCCYYCCC..",
    "..CCCRRCCCRRCC..",
    ".CCCCCCCCCCCCCC.",
    "CCCCCCCCCCCCCCCC",
    "CCBCCCCYYCCCCBCC",
    "CCBCCYYYYYYCCBCC",
    "CCCCCCYYYYCCCCCC",
    ".CCCCCCCCCCCCCC.",
    "..CC.CCCCCC.CC..",
    "..C..CC..CC..C..",
    ".....C....C.....",
    "................",
    "................"
};

static const char *bossDamagedGrid1[16] = {
    "......CCCC......",
    "....CCCCCCCC....",
    "...CCCCCCCCCC...",
    "..CCCYYCCYYCCC..",
    "..CCCRRCCCRRCC..",
    ".CCCCCCCCCCCCCC.",
    ".CCCCCCCCCCCCCC.",
    "CCBCCCCYYCCCCBCC",
    "CCBCCYYYYYYCCBCC",
    "CCCCCCYYYYCCCCCC",
    ".CCCCCCCCCCCCCC.",
    "...CCCCCCCCCC...",
    "...C.CC..CC.C...",
    ".....C....C.....",
    "................",
    "................"
};

//----------------------------------------------------------------------------------
// Internal Helpers
//----------------------------------------------------------------------------------
static Color DecodePixelChar(char ch)
{
    switch (ch)
    {
        case 'W': return (Color){ 245, 248, 255, 255 };
        case 'R': return (Color){ 240, 48, 58, 255 };
        case 'B': return (Color){ 48, 128, 255, 255 };
        case 'C': return (Color){ 72, 224, 255, 255 };
        case 'Y': return (Color){ 255, 224, 48, 255 };
        case 'G': return (Color){ 64, 212, 88, 255 };
        case 'D': return (Color){ 28, 130, 56, 255 };
        case 'O': return (Color){ 255, 148, 36, 255 };
        default:  return BLANK;
    }
}

static Texture2D BuildPixelTexture(const char *grid[16])
{
    Image img = GenImageColor(16, 16, BLANK);

    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            Color col = DecodePixelChar(grid[y][x]);
            if (col.a > 0) ImageDrawPixel(&img, x, y, col);
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    UnloadImage(img);

    return tex;
}

static Sound BuildSweepSound(float duration, float startFreq, float endFreq, float volume, bool squareWave)
{
    const unsigned int sampleRate = 44100;
    unsigned int frameCount = (unsigned int)(duration*(float)sampleRate);
    short *samples = (short *)calloc(frameCount, sizeof(short));
    float phase = 0.0f;

    for (unsigned int i = 0; i < frameCount; i++)
    {
        float t = (float)i/(float)frameCount;
        float freq = startFreq + (endFreq - startFreq)*t;
        float env = (1.0f - t);
        phase += 2.0f*PI*freq/(float)sampleRate;

        float val = sinf(phase);
        if (squareWave) val = (val >= 0.0f)? 1.0f : -1.0f;

        samples[i] = (short)(val*env*volume*32767.0f);
    }

    Wave wave = {
        .frameCount = frameCount,
        .sampleRate = sampleRate,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };

    Sound sfx = LoadSoundFromWave(wave);
    free(samples);
    return sfx;
}

static Sound BuildNoiseExplosionSound(float duration, float volume, float cutoffRate)
{
    const unsigned int sampleRate = 44100;
    unsigned int frameCount = (unsigned int)(duration*(float)sampleRate);
    short *samples = (short *)calloc(frameCount, sizeof(short));
    float lowPass = 0.0f;
    unsigned int seed = 0x12345678u;

    for (unsigned int i = 0; i < frameCount; i++)
    {
        float t = (float)i/(float)frameCount;
        float env = (1.0f - t)*(1.0f - t);

        seed = seed*1664525u + 1013904223u;
        float white = ((float)((seed >> 16) & 0xFFFF)/32768.0f) - 1.0f;
        lowPass += cutoffRate*(white - lowPass);

        samples[i] = (short)(lowPass*env*volume*32767.0f);
    }

    Wave wave = {
        .frameCount = frameCount,
        .sampleRate = sampleRate,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };

    Sound sfx = LoadSoundFromWave(wave);
    free(samples);
    return sfx;
}

static Sound BuildChimeSound(void)
{
    const unsigned int sampleRate = 44100;
    const float notes[4] = { 523.25f, 659.25f, 783.99f, 1046.50f };
    const float noteDur = 0.09f;
    unsigned int noteFrames = (unsigned int)(noteDur*(float)sampleRate);
    unsigned int frameCount = noteFrames*4;
    short *samples = (short *)calloc(frameCount, sizeof(short));
    float phase = 0.0f;

    for (unsigned int i = 0; i < frameCount; i++)
    {
        unsigned int noteIdx = i/noteFrames;
        if (noteIdx > 3) noteIdx = 3;
        float localT = (float)(i%noteFrames)/(float)noteFrames;
        float env = (1.0f - localT*0.7f);

        phase += 2.0f*PI*notes[noteIdx]/(float)sampleRate;
        float val = (sinf(phase) >= 0.0f)? 0.8f : -0.8f;
        samples[i] = (short)(val*env*0.22f*32767.0f);
    }

    Wave wave = {
        .frameCount = frameCount,
        .sampleRate = sampleRate,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };

    Sound sfx = LoadSoundFromWave(wave);
    free(samples);
    return sfx;
}

//----------------------------------------------------------------------------------
// Public Functions
//----------------------------------------------------------------------------------
void InitGalagaAssets(void)
{
    if (galagaAssets.loaded) return;

    galagaAssets.playerSprite = BuildPixelTexture(playerGrid);

    galagaAssets.beeSprites[0] = BuildPixelTexture(beeGrid0);
    galagaAssets.beeSprites[1] = BuildPixelTexture(beeGrid1);

    galagaAssets.butterflySprites[0] = BuildPixelTexture(butterflyGrid0);
    galagaAssets.butterflySprites[1] = BuildPixelTexture(butterflyGrid1);

    galagaAssets.bossHealthySprites[0] = BuildPixelTexture(bossHealthyGrid0);
    galagaAssets.bossHealthySprites[1] = BuildPixelTexture(bossHealthyGrid1);

    galagaAssets.bossDamagedSprites[0] = BuildPixelTexture(bossDamagedGrid0);
    galagaAssets.bossDamagedSprites[1] = BuildPixelTexture(bossDamagedGrid1);

    galagaAssets.sfxShoot = BuildSweepSound(0.11f, 1180.0f, 340.0f, 0.24f, true);
    galagaAssets.sfxEnemyHit = BuildSweepSound(0.09f, 520.0f, 880.0f, 0.25f, true);
    galagaAssets.sfxEnemyDestroy = BuildNoiseExplosionSound(0.20f, 0.35f, 0.35f);
    galagaAssets.sfxPlayerDestroy = BuildNoiseExplosionSound(0.55f, 0.45f, 0.14f);
    galagaAssets.sfxDive = BuildSweepSound(0.24f, 760.0f, 280.0f, 0.14f, false);
    galagaAssets.sfxStageStart = BuildChimeSound();

    galagaAssets.loaded = true;
}

void UnloadGalagaAssets(void)
{
    if (!galagaAssets.loaded) return;

    UnloadTexture(galagaAssets.playerSprite);

    for (int i = 0; i < 2; i++)
    {
        UnloadTexture(galagaAssets.beeSprites[i]);
        UnloadTexture(galagaAssets.butterflySprites[i]);
        UnloadTexture(galagaAssets.bossHealthySprites[i]);
        UnloadTexture(galagaAssets.bossDamagedSprites[i]);
    }

    UnloadSound(galagaAssets.sfxShoot);
    UnloadSound(galagaAssets.sfxEnemyHit);
    UnloadSound(galagaAssets.sfxEnemyDestroy);
    UnloadSound(galagaAssets.sfxPlayerDestroy);
    UnloadSound(galagaAssets.sfxDive);
    UnloadSound(galagaAssets.sfxStageStart);

    galagaAssets.loaded = false;
}
