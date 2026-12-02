/**********************************************************************************************
*
*   Raylaba - Galaga Clone
*
*   Gameplay Screen Functions Definitions (Init, Update, Draw, Unload)
*
**********************************************************************************************/

#include "raylib.h"
#include "screens.h"
#include "galaga_assets.h"
#include "galaga_starfield.h"

#include <math.h>
#include <stddef.h>

#ifndef PI
    #define PI 3.14159265358979323846f
#endif

//----------------------------------------------------------------------------------
// Defines and Types
//----------------------------------------------------------------------------------
#define MAX_ENEMIES         40
#define MAX_PLAYER_BULLETS  2
#define MAX_ENEMY_BULLETS   16
#define MAX_PARTICLES       128
#define MAX_POPUPS          16

#define PLAYFIELD_LEFT      26.0f
#define PLAYFIELD_RIGHT     514.0f
#define PLAYFIELD_TOP       80.0f
#define PLAYFIELD_BOTTOM    698.0f
#define PLAYER_Y            674.0f
#define PLAYER_SPEED        290.0f
#define PLAYER_BULLET_SPEED 660.0f

typedef enum GameplayState
{
    STATE_STAGE_INTRO = 0,
    STATE_PLAYING,
    STATE_PLAYER_RESPAWN,
    STATE_STAGE_CLEAR,
    STATE_PAUSED,
    STATE_GAME_OVER
} GameplayState;

typedef enum EnemyType
{
    ENEMY_BEE = 0,
    ENEMY_BUTTERFLY,
    ENEMY_BOSS
} EnemyType;

typedef enum EnemyState
{
    ENEMY_INACTIVE = 0,
    ENEMY_WAITING,
    ENEMY_ENTERING,
    ENEMY_DOCKING,
    ENEMY_FORMATION,
    ENEMY_DIVING,
    ENEMY_RETURNING
} EnemyState;

typedef struct Player
{
    Vector2 position;
    bool alive;
    float fireCooldown;
    float invulnTimer;
} Player;

typedef struct Bullet
{
    Vector2 position;
    Vector2 velocity;
    bool active;
} Bullet;

typedef struct Enemy
{
    EnemyType type;
    EnemyState state;
    int hp;
    int maxHp;
    int row;
    int col;
    int squad;

    Vector2 position;
    Vector2 velocity;
    float rotation;

    float spawnDelay;
    float pathT;
    float pathDuration;
    Vector2 p0;
    Vector2 p1;
    Vector2 p2;
    Vector2 p3;

    float diveTimer;
    float divePhaseX;
    float diveTargetX;
    int diveSign;
    int shotsLeft;
    float nextShotTime;
} Enemy;

typedef struct Particle
{
    Vector2 position;
    Vector2 velocity;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
} Particle;

typedef struct ScorePopup
{
    Vector2 position;
    int points;
    float timer;
    Color color;
    bool active;
} ScorePopup;

//----------------------------------------------------------------------------------
// Module Variables Definition (local)
//----------------------------------------------------------------------------------
static int finishScreen = 0;
static GameplayState gameState = STATE_STAGE_INTRO;
static float stateTimer = 0.0f;

static Player player = { 0 };
static int playerLives = 3;
static int nextExtraLifeScore = 20000;

static Bullet playerBullets[MAX_PLAYER_BULLETS] = { 0 };
static Bullet enemyBullets[MAX_ENEMY_BULLETS] = { 0 };
static Enemy enemies[MAX_ENEMIES] = { 0 };
static Particle particles[MAX_PARTICLES] = { 0 };
static ScorePopup popups[MAX_POPUPS] = { 0 };

static float formationTimer = 0.0f;
static float animTimer = 0.0f;
static float globalDiveCooldown = 2.0f;

//----------------------------------------------------------------------------------
// Internal Math & Helper Functions
//----------------------------------------------------------------------------------
static Vector2 EvalCubicBezier(Vector2 p0, Vector2 p1, Vector2 p2, Vector2 p3, float t)
{
    float u = 1.0f - t;
    float tt = t*t;
    float uu = u*u;
    float uuu = uu*u;
    float ttt = tt*t;

    Vector2 res = {
        uuu*p0.x + 3.0f*uu*t*p1.x + 3.0f*u*tt*p2.x + ttt*p3.x,
        uuu*p0.y + 3.0f*uu*t*p1.y + 3.0f*u*tt*p2.y + ttt*p3.y
    };
    return res;
}

static Vector2 EvalCubicBezierTangent(Vector2 p0, Vector2 p1, Vector2 p2, Vector2 p3, float t)
{
    float u = 1.0f - t;
    Vector2 res = {
        3.0f*u*u*(p1.x - p0.x) + 6.0f*u*t*(p2.x - p1.x) + 3.0f*t*t*(p3.x - p2.x),
        3.0f*u*u*(p1.y - p0.y) + 6.0f*u*t*(p2.y - p1.y) + 3.0f*t*t*(p3.y - p2.y)
    };
    return res;
}

static float AngleFromVelocity(Vector2 vel)
{
    if ((vel.x*vel.x + vel.y*vel.y) < 0.0001f) return 0.0f;
    return atan2f(vel.x, -vel.y)*RAD2DEG;
}

static float MoveAngleToward(float current, float target, float maxDelta)
{
    float diff = target - current;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;

    if (fabsf(diff) <= maxDelta) return target;
    return current + ((diff > 0.0f)? maxDelta : -maxDelta);
}

static int CountEnemiesEnteringOrWaiting(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if ((enemies[i].state == ENEMY_WAITING) ||
            (enemies[i].state == ENEMY_ENTERING) ||
            (enemies[i].state == ENEMY_DOCKING))
        {
            count++;
        }
    }
    return count;
}

static int CountActiveEnemies(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].state != ENEMY_INACTIVE) count++;
    }
    return count;
}

static int CountDivingEnemies(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if ((enemies[i].state == ENEMY_DIVING) || (enemies[i].state == ENEMY_RETURNING))
        {
            count++;
        }
    }
    return count;
}

static Vector2 GetFormationSlotPos(int row, int col)
{
    float centerX = 270.0f + sinf(formationTimer*1.35f)*36.0f;
    float baseY = 126.0f;
    float colSpacing = 40.0f;
    float rowSpacing = 38.0f;

    float breathe = 0.0f;
    if (CountEnemiesEnteringOrWaiting() == 0)
    {
        breathe = (sinf(formationTimer*2.2f)*0.5f + 0.5f)*7.0f;
    }

    float dx = ((float)col - 4.5f)*(colSpacing + breathe*0.55f);
    float dy = (float)row*(rowSpacing + breathe*0.25f);

    Vector2 pos = { centerX + dx, baseY + dy };
    return pos;
}

static void AddScore(int points)
{
    gameScore += points;
    if (gameScore > gameHighScore) gameHighScore = gameScore;

    if (gameScore >= nextExtraLifeScore)
    {
        playerLives++;
        nextExtraLifeScore += 70000;
        PlaySound(galagaAssets.sfxStageStart);
    }
}

static void SpawnParticles(Vector2 pos, Color color, int count, float speedMin, float speedMax, float lifeTime)
{
    int spawned = 0;
    for (int i = 0; (i < MAX_PARTICLES) && (spawned < count); i++)
    {
        if (!particles[i].active)
        {
            float angle = (float)GetRandomValue(0, 359)*DEG2RAD;
            float speed = speedMin + ((float)GetRandomValue(0, 100)/100.0f)*(speedMax - speedMin);

            particles[i].position = pos;
            particles[i].velocity = (Vector2){ cosf(angle)*speed, sinf(angle)*speed };
            particles[i].life = lifeTime*(0.6f + (float)GetRandomValue(0, 40)*0.01f);
            particles[i].maxLife = particles[i].life;
            particles[i].size = (float)GetRandomValue(2, 5);
            particles[i].color = color;
            particles[i].active = true;
            spawned++;
        }
    }
}

static void SpawnScorePopup(Vector2 pos, int points, Color color)
{
    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (!popups[i].active)
        {
            popups[i].position = pos;
            popups[i].points = points;
            popups[i].timer = 0.75f;
            popups[i].color = color;
            popups[i].active = true;
            return;
        }
    }
}

static void FireEnemyBullet(Vector2 fromPos)
{
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        if (!enemyBullets[i].active)
        {
            Vector2 target = player.position;
            float dx = target.x - fromPos.x;
            float dy = target.y - fromPos.y;
            float len = sqrtf(dx*dx + dy*dy);
            if (len < 1.0f) len = 1.0f;

            // Keep shots primarily downward with slight aim toward player
            float speed = 250.0f + (float)(gameStage - 1)*18.0f;
            if (speed > 380.0f) speed = 380.0f;

            float dirX = dx/len;
            float dirY = dy/len;
            if (dirY < 0.65f)
            {
                dirY = 0.75f;
                float norm = sqrtf(dirX*dirX + dirY*dirY);
                dirX /= norm;
                dirY /= norm;
            }

            enemyBullets[i].position = fromPos;
            enemyBullets[i].velocity = (Vector2){ dirX*speed, dirY*speed };
            enemyBullets[i].active = true;
            return;
        }
    }
}

static void ConfigureSquadEntryPath(Enemy *e, int indexInSquad)
{
    Vector2 target = GetFormationSlotPos(e->row, e->col);
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();
    bool leftSide = (indexInSquad < 4);

    if (e->squad == 0)
    {
        // Squad 0: Top-center swoop splitting left/right
        float sign = leftSide? -1.0f : 1.0f;
        e->p0 = (Vector2){ 270.0f + sign*24.0f, -24.0f };
        e->p1 = (Vector2){ 270.0f + sign*190.0f, 160.0f };
        e->p2 = (Vector2){ 270.0f + sign*160.0f, 410.0f };
        e->p3 = (Vector2){ target.x, target.y + 40.0f };
        e->pathDuration = 1.35f;
    }
    else if (e->squad == 1)
    {
        // Squad 1: Enter from lower-left flank and loop up
        e->p0 = (Vector2){ -24.0f, screenH*0.62f };
        e->p1 = (Vector2){ 180.0f, screenH*0.58f };
        e->p2 = (Vector2){ 110.0f, 190.0f };
        e->p3 = (Vector2){ target.x, target.y + 20.0f };
        e->pathDuration = 1.45f;
    }
    else if (e->squad == 2)
    {
        // Squad 2: Enter from lower-right flank and loop up
        e->p0 = (Vector2){ screenW + 24.0f, screenH*0.62f };
        e->p1 = (Vector2){ screenW - 180.0f, screenH*0.58f };
        e->p2 = (Vector2){ screenW - 110.0f, 190.0f };
        e->p3 = (Vector2){ target.x, target.y + 20.0f };
        e->pathDuration = 1.45f;
    }
    else if (e->squad == 3)
    {
        // Squad 3: Sweeping arc from top-left
        e->p0 = (Vector2){ 40.0f, -24.0f };
        e->p1 = (Vector2){ 420.0f, 220.0f };
        e->p2 = (Vector2){ 80.0f, 430.0f };
        e->p3 = (Vector2){ target.x, target.y + 24.0f };
        e->pathDuration = 1.50f;
    }
    else
    {
        // Squad 4: Sweeping arc from top-right
        e->p0 = (Vector2){ screenW - 40.0f, -24.0f };
        e->p1 = (Vector2){ 120.0f, 220.0f };
        e->p2 = (Vector2){ screenW - 80.0f, 430.0f };
        e->p3 = (Vector2){ target.x, target.y + 24.0f };
        e->pathDuration = 1.50f;
    }

    e->position = e->p0;
}

static void SetupWave(void)
{
    int idx = 0;

    // Clear bullets
    for (int i = 0; i < MAX_PLAYER_BULLETS; i++) playerBullets[i].active = false;
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++) enemyBullets[i].active = false;

    // Row 0: 4 Boss Galagas (cols 3..6)
    for (int col = 3; col <= 6; col++)
    {
        enemies[idx].type = ENEMY_BOSS;
        enemies[idx].hp = 2;
        enemies[idx].maxHp = 2;
        enemies[idx].row = 0;
        enemies[idx].col = col;
        idx++;
    }

    // Rows 1..2: 16 Butterflies (cols 1..8)
    for (int row = 1; row <= 2; row++)
    {
        for (int col = 1; col <= 8; col++)
        {
            enemies[idx].type = ENEMY_BUTTERFLY;
            enemies[idx].hp = 1;
            enemies[idx].maxHp = 1;
            enemies[idx].row = row;
            enemies[idx].col = col;
            idx++;
        }
    }

    // Rows 3..4: 20 Bees (cols 0..9)
    for (int row = 3; row <= 4; row++)
    {
        for (int col = 0; col <= 9; col++)
        {
            enemies[idx].type = ENEMY_BEE;
            enemies[idx].hp = 1;
            enemies[idx].maxHp = 1;
            enemies[idx].row = row;
            enemies[idx].col = col;
            idx++;
        }
    }

    // Assign squads and staggered spawn delays
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        int squad = i/8;
        int memberIdx = i%8;

        enemies[i].squad = squad;
        enemies[i].state = ENEMY_WAITING;
        enemies[i].pathT = 0.0f;
        enemies[i].rotation = 0.0f;
        enemies[i].velocity = (Vector2){ 0.0f, 0.0f };
        enemies[i].spawnDelay = (float)squad*2.1f + (float)memberIdx*0.14f;

        ConfigureSquadEntryPath(&enemies[i], memberIdx);
    }

    formationTimer = 0.0f;
    globalDiveCooldown = 2.6f;
}

static void LaunchDiver(Enemy *e)
{
    e->state = ENEMY_DIVING;
    e->diveTimer = 0.0f;
    e->divePhaseX = e->position.x;
    e->diveTargetX = player.position.x;
    e->diveSign = (e->position.x < 270.0f)? -1 : 1;
    e->shotsLeft = (gameStage >= 3)? 2 : 1;
    e->nextShotTime = 0.55f + (float)GetRandomValue(0, 25)*0.01f;

    PlaySound(galagaAssets.sfxDive);
}

static void TryTriggerDives(float dt)
{
    int activeCount = CountActiveEnemies();
    if (activeCount == 0) return;

    // Wait until most enemies are in formation before diving starts
    if (CountEnemiesEnteringOrWaiting() > 16) return;

    int maxConcurrentDivers = 2 + (gameStage - 1)/2;
    if (maxConcurrentDivers > 5) maxConcurrentDivers = 5;
    if (activeCount <= 6) maxConcurrentDivers = activeCount;

    if (CountDivingEnemies() >= maxConcurrentDivers) return;

    globalDiveCooldown -= dt;
    if (globalDiveCooldown > 0.0f) return;

    // Collect candidate docked enemies
    int candidates[MAX_ENEMIES] = { 0 };
    int candidateCount = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].state == ENEMY_FORMATION)
        {
            candidates[candidateCount++] = i;
        }
    }

    if (candidateCount > 0)
    {
        int pick = candidates[GetRandomValue(0, candidateCount - 1)];
        LaunchDiver(&enemies[pick]);
    }

    float baseCooldown = 1.85f - (float)(gameStage - 1)*0.14f;
    if (activeCount <= 8) baseCooldown *= 0.55f;
    if (baseCooldown < 0.45f) baseCooldown = 0.45f;
    globalDiveCooldown = baseCooldown + (float)GetRandomValue(0, 45)*0.01f;
}

static void DestroyEnemy(Enemy *e)
{
    bool divingBonus = (e->state == ENEMY_DIVING) || (e->state == ENEMY_RETURNING) || (e->state == ENEMY_ENTERING);
    int points = 50;
    Color popColor = YELLOW;

    if (e->type == ENEMY_BEE)
    {
        points = divingBonus? 100 : 50;
        popColor = YELLOW;
    }
    else if (e->type == ENEMY_BUTTERFLY)
    {
        points = divingBonus? 160 : 80;
        popColor = (Color){ 255, 110, 110, 255 };
    }
    else if (e->type == ENEMY_BOSS)
    {
        points = divingBonus? 400 : 150;
        popColor = (Color){ 90, 255, 120, 255 };
    }

    AddScore(points);
    SpawnParticles(e->position, popColor, 18, 60.0f, 220.0f, 0.45f);
    SpawnParticles(e->position, WHITE, 8, 40.0f, 150.0f, 0.30f);

    if (divingBonus || (e->type == ENEMY_BOSS))
    {
        SpawnScorePopup(e->position, points, popColor);
    }

    PlaySound(galagaAssets.sfxEnemyDestroy);
    e->state = ENEMY_INACTIVE;
}

static void KillPlayer(void)
{
    if (!player.alive || (player.invulnTimer > 0.0f)) return;

    player.alive = false;
    playerLives--;
    SpawnParticles(player.position, WHITE, 28, 70.0f, 260.0f, 0.65f);
    SpawnParticles(player.position, RED, 20, 50.0f, 200.0f, 0.55f);
    PlaySound(galagaAssets.sfxPlayerDestroy);

    if (playerLives <= 0)
    {
        gameState = STATE_GAME_OVER;
        stateTimer = 2.4f;
    }
    else
    {
        gameState = STATE_PLAYER_RESPAWN;
        stateTimer = 1.9f;
    }
}

static void UpdatePlayer(float dt)
{
    if (!player.alive) return;

    if (player.invulnTimer > 0.0f)
    {
        player.invulnTimer -= dt;
        if (player.invulnTimer < 0.0f) player.invulnTimer = 0.0f;
    }

    float moveX = 0.0f;
    float moveY = 0.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) moveX -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) moveX += 1.0f;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) moveY -= 1.0f;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) moveY += 1.0f;

    float moveLen = sqrtf(moveX*moveX + moveY*moveY);
    if (moveLen > 0.0f)
    {
        moveX /= moveLen;
        moveY /= moveLen;
    }

    player.position.x += moveX*PLAYER_SPEED*dt;
    player.position.y += moveY*PLAYER_SPEED*dt;
    if (player.position.x < PLAYFIELD_LEFT) player.position.x = PLAYFIELD_LEFT;
    if (player.position.x > PLAYFIELD_RIGHT) player.position.x = PLAYFIELD_RIGHT;
    if (player.position.y < PLAYFIELD_TOP) player.position.y = PLAYFIELD_TOP;
    if (player.position.y > PLAYFIELD_BOTTOM) player.position.y = PLAYFIELD_BOTTOM;

    if (player.fireCooldown > 0.0f) player.fireCooldown -= dt;

    bool firePressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_Z);
    bool fireHeld = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z);

    if ((firePressed || (fireHeld && (player.fireCooldown <= 0.0f))) && (player.fireCooldown <= 0.0f))
    {
        for (int i = 0; i < MAX_PLAYER_BULLETS; i++)
        {
            if (!playerBullets[i].active)
            {
                playerBullets[i].active = true;
                playerBullets[i].position = (Vector2){ player.position.x, player.position.y - 16.0f };
                playerBullets[i].velocity = (Vector2){ 0.0f, -PLAYER_BULLET_SPEED };
                player.fireCooldown = 0.12f;
                gameShotsFired++;
                PlaySound(galagaAssets.sfxShoot);
                break;
            }
        }
    }
}

static void UpdateBullets(float dt)
{
    for (int i = 0; i < MAX_PLAYER_BULLETS; i++)
    {
        if (!playerBullets[i].active) continue;

        playerBullets[i].position.x += playerBullets[i].velocity.x*dt;
        playerBullets[i].position.y += playerBullets[i].velocity.y*dt;

        if (playerBullets[i].position.y < 60.0f)
        {
            playerBullets[i].active = false;
        }
    }

    float screenH = (float)GetScreenHeight();
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        if (!enemyBullets[i].active) continue;

        enemyBullets[i].position.x += enemyBullets[i].velocity.x*dt;
        enemyBullets[i].position.y += enemyBullets[i].velocity.y*dt;

        if ((enemyBullets[i].position.y > screenH + 16.0f) ||
            (enemyBullets[i].position.x < -16.0f) ||
            (enemyBullets[i].position.x > (float)GetScreenWidth() + 16.0f))
        {
            enemyBullets[i].active = false;
        }
    }
}

static void UpdateEnemies(float dt, bool allowDives)
{
    float screenH = (float)GetScreenHeight();
    float diveSpeedY = 235.0f + (float)(gameStage - 1)*18.0f;
    if (diveSpeedY > 360.0f) diveSpeedY = 360.0f;

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy *e = &enemies[i];
        if (e->state == ENEMY_INACTIVE) continue;

        if (e->state == ENEMY_WAITING)
        {
            e->spawnDelay -= dt;
            if (e->spawnDelay <= 0.0f)
            {
                e->state = ENEMY_ENTERING;
                e->pathT = 0.0f;
            }
        }
        else if (e->state == ENEMY_ENTERING)
        {
            e->pathT += dt/e->pathDuration;
            if (e->pathT >= 1.0f)
            {
                e->pathT = 1.0f;
                e->state = ENEMY_DOCKING;
            }

            e->position = EvalCubicBezier(e->p0, e->p1, e->p2, e->p3, e->pathT);
            Vector2 tan = EvalCubicBezierTangent(e->p0, e->p1, e->p2, e->p3, e->pathT);
            e->rotation = AngleFromVelocity(tan);
        }
        else if ((e->state == ENEMY_DOCKING) || (e->state == ENEMY_RETURNING))
        {
            Vector2 slot = GetFormationSlotPos(e->row, e->col);
            float dx = slot.x - e->position.x;
            float dy = slot.y - e->position.y;
            float dist = sqrtf(dx*dx + dy*dy);
            float dockSpeed = 340.0f;

            if (dist <= dockSpeed*dt)
            {
                e->position = slot;
                e->rotation = 0.0f;
                e->state = ENEMY_FORMATION;
            }
            else
            {
                Vector2 vel = { (dx/dist)*dockSpeed, (dy/dist)*dockSpeed };
                e->position.x += vel.x*dt;
                e->position.y += vel.y*dt;
                float targetRot = (dist < 40.0f)? 0.0f : AngleFromVelocity(vel);
                e->rotation = MoveAngleToward(e->rotation, targetRot, 540.0f*dt);
            }
        }
        else if (e->state == ENEMY_FORMATION)
        {
            e->position = GetFormationSlotPos(e->row, e->col);
            e->rotation = MoveAngleToward(e->rotation, 0.0f, 360.0f*dt);
        }
        else if (e->state == ENEMY_DIVING)
        {
            Vector2 prevPos = e->position;
            e->diveTimer += dt;

            if (e->diveTimer < 0.42f)
            {
                // Opening loop bank upward and outward
                float t = e->diveTimer/0.42f;
                float angle = t*PI;
                e->position.x += (float)e->diveSign*110.0f*cosf(angle*0.5f)*dt;
                e->position.y -= 130.0f*cosf(angle)*dt;
            }
            else
            {
                // Swoop toward player with sinusoidal weave
                float swoopT = e->diveTimer - 0.42f;
                float targetX = e->diveTargetX + sinf(swoopT*4.6f)*68.0f*(float)e->diveSign;
                float steerX = (targetX - e->position.x)*2.4f;
                if (steerX > 220.0f) steerX = 220.0f;
                if (steerX < -220.0f) steerX = -220.0f;

                e->position.x += steerX*dt;
                e->position.y += diveSpeedY*dt;

                // Fire aimed shots on descent
                if (allowDives && (e->shotsLeft > 0) && (e->diveTimer >= e->nextShotTime) && (e->position.y < 470.0f))
                {
                    FireEnemyBullet(e->position);
                    e->shotsLeft--;
                    e->nextShotTime += 0.34f;
                }
            }

            Vector2 moveVec = { e->position.x - prevPos.x, e->position.y - prevPos.y };
            e->rotation = MoveAngleToward(e->rotation, AngleFromVelocity(moveVec), 600.0f*dt);

            if (e->position.y > screenH + 28.0f)
            {
                // Wrap to top and fly back to formation slot
                if (allowDives && (CountActiveEnemies() <= 4) && player.alive)
                {
                    // Final few enemies keep diving aggressively
                    e->position = (Vector2){ (float)GetRandomValue(60, 480), -28.0f };
                    e->diveTimer = 0.45f;
                    e->diveTargetX = player.position.x;
                    e->shotsLeft = 1;
                    e->nextShotTime = 0.70f;
                }
                else
                {
                    Vector2 slot = GetFormationSlotPos(e->row, e->col);
                    e->position = (Vector2){ slot.x, -28.0f };
                    e->state = ENEMY_RETURNING;
                }
            }
        }
    }

    if (allowDives) TryTriggerDives(dt);
}

static void CheckCollisions(void)
{
    // Player bullets vs Enemies
    for (int b = 0; b < MAX_PLAYER_BULLETS; b++)
    {
        if (!playerBullets[b].active) continue;

        for (int i = 0; i < MAX_ENEMIES; i++)
        {
            Enemy *e = &enemies[i];
            if ((e->state == ENEMY_INACTIVE) || (e->state == ENEMY_WAITING)) continue;

            float dx = playerBullets[b].position.x - e->position.x;
            float dy = playerBullets[b].position.y - e->position.y;
            if ((dx*dx + dy*dy) <= (15.0f*15.0f))
            {
                playerBullets[b].active = false;
                gameShotsHit++;
                e->hp--;

                if (e->hp > 0)
                {
                    SpawnParticles(e->position, SKYBLUE, 8, 40.0f, 140.0f, 0.25f);
                    PlaySound(galagaAssets.sfxEnemyHit);
                }
                else
                {
                    DestroyEnemy(e);
                }
                break;
            }
        }
    }

    if (!player.alive || (player.invulnTimer > 0.0f)) return;

    // Enemy bullets vs Player
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        if (!enemyBullets[i].active) continue;

        float dx = enemyBullets[i].position.x - player.position.x;
        float dy = enemyBullets[i].position.y - player.position.y;
        if ((dx*dx + dy*dy) <= (12.0f*12.0f))
        {
            enemyBullets[i].active = false;
            KillPlayer();
            return;
        }
    }

    // Diving/Entering Enemies vs Player
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy *e = &enemies[i];
        if ((e->state == ENEMY_INACTIVE) || (e->state == ENEMY_WAITING)) continue;

        float dx = e->position.x - player.position.x;
        float dy = e->position.y - player.position.y;
        if ((dx*dx + dy*dy) <= (20.0f*20.0f))
        {
            DestroyEnemy(e);
            KillPlayer();
            return;
        }
    }
}

static void UpdateParticlesAndPopups(float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active) continue;

        particles[i].position.x += particles[i].velocity.x*dt;
        particles[i].position.y += particles[i].velocity.y*dt;
        particles[i].life -= dt;
        if (particles[i].life <= 0.0f) particles[i].active = false;
    }

    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (!popups[i].active) continue;

        popups[i].position.y -= 28.0f*dt;
        popups[i].timer -= dt;
        if (popups[i].timer <= 0.0f) popups[i].active = false;
    }
}

static Texture2D GetEnemyTexture(const Enemy *e, int frame)
{
    if (e->type == ENEMY_BEE) return galagaAssets.beeSprites[frame];
    if (e->type == ENEMY_BUTTERFLY) return galagaAssets.butterflySprites[frame];

    if (e->hp >= 2) return galagaAssets.bossHealthySprites[frame];
    return galagaAssets.bossDamagedSprites[frame];
}

static void DrawCenteredBanner(const char *text, int y, int fontSize, Color color)
{
    Vector2 size = MeasureTextEx(font, text, (float)fontSize, GAME_FONT_SPACING);
    DrawTextEx(font, text, (Vector2){ (GetScreenWidth() - size.x)/2.0f, (float)y }, (float)fontSize, GAME_FONT_SPACING, color);
}

static void DrawHUD(void)
{
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();

    // Top bar
    DrawTextEx(font, "1UP", (Vector2){ 38.0f, 12.0f }, 18.0f, GAME_FONT_SPACING, RED);
    DrawTextEx(font, TextFormat("%06d", gameScore), (Vector2){ 26.0f, 34.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    Vector2 highTitleSize = MeasureTextEx(font, "HIGH SCORE", 18.0f, GAME_FONT_SPACING);
    DrawTextEx(font, "HIGH SCORE", (Vector2){ (screenW - highTitleSize.x)/2.0f, 12.0f }, 18.0f, GAME_FONT_SPACING, RED);
    const char *highValText = TextFormat("%06d", gameHighScore);
    Vector2 highValSize = MeasureTextEx(font, highValText, 22.0f, GAME_FONT_SPACING);
    DrawTextEx(font, highValText, (Vector2){ (screenW - highValSize.x)/2.0f, 34.0f }, 22.0f, GAME_FONT_SPACING, WHITE);

    DrawTextEx(font, "STAGE", (Vector2){ (float)(screenW - 96), 12.0f }, 18.0f, GAME_FONT_SPACING, SKYBLUE);
    DrawTextEx(font, TextFormat("%02d", gameStage), (Vector2){ (float)(screenW - 72), 34.0f }, 22.0f, GAME_FONT_SPACING, YELLOW);

    // Bottom bar: Lives on left (reserve ships excluding active fighter)
    int displayLives = playerLives - 1;
    if (displayLives < 0) displayLives = 0;
    if (displayLives > 6) displayLives = 6;

    Rectangle src = { 0.0f, 0.0f, 16.0f, 16.0f };
    Vector2 origin = { 0.0f, 0.0f };
    for (int i = 0; i < displayLives; i++)
    {
        Rectangle dst = { 24.0f + (float)i*28.0f, (float)screenH - 36.0f, 24.0f, 24.0f };
        DrawTexturePro(galagaAssets.playerSprite, src, dst, origin, 0.0f, WHITE);
    }

    // Bottom bar: Stage badges on right (10s in red, 5s in yellow, 1s in cyan)
    int rem = gameStage;
    int tens = rem/10;
    rem %= 10;
    int fives = rem/5;
    int ones = rem%5;

    float badgeX = (float)screenW - 24.0f;
    float badgeY = (float)screenH - 32.0f;

    for (int i = 0; i < ones; i++)
    {
        badgeX -= 14.0f;
        DrawRectangle((int)badgeX, (int)badgeY + 4, 4, 14, WHITE);
        DrawTriangle((Vector2){ badgeX + 4.0f, badgeY + 4.0f },
                     (Vector2){ badgeX + 4.0f, badgeY + 12.0f },
                     (Vector2){ badgeX + 12.0f, badgeY + 8.0f }, SKYBLUE);
    }
    for (int i = 0; i < fives; i++)
    {
        badgeX -= 18.0f;
        DrawRectangle((int)badgeX, (int)badgeY + 2, 4, 16, WHITE);
        DrawTriangle((Vector2){ badgeX + 4.0f, badgeY + 2.0f },
                     (Vector2){ badgeX + 4.0f, badgeY + 12.0f },
                     (Vector2){ badgeX + 16.0f, badgeY + 7.0f }, YELLOW);
    }
    for (int i = 0; i < tens; i++)
    {
        badgeX -= 22.0f;
        DrawRectangle((int)badgeX, (int)badgeY, 4, 18, WHITE);
        DrawTriangle((Vector2){ badgeX + 4.0f, badgeY },
                     (Vector2){ badgeX + 4.0f, badgeY + 13.0f },
                     (Vector2){ badgeX + 19.0f, badgeY + 6.5f }, RED);
    }
}

//----------------------------------------------------------------------------------
// Gameplay Screen Functions Definition
//----------------------------------------------------------------------------------
void InitGameplayScreen(void)
{
    finishScreen = 0;

    gameScore = 0;
    gameStage = 1;
    gameShotsFired = 0;
    gameShotsHit = 0;

    playerLives = 3;
    nextExtraLifeScore = 20000;

    player.position = (Vector2){ 270.0f, PLAYER_Y };
    player.alive = true;
    player.fireCooldown = 0.0f;
    player.invulnTimer = 0.0f;

    for (int i = 0; i < MAX_PARTICLES; i++) particles[i].active = false;
    for (int i = 0; i < MAX_POPUPS; i++) popups[i].active = false;

    SetupWave();
    gameState = STATE_STAGE_INTRO;
    stateTimer = 1.6f;
    animTimer = 0.0f;
    PlaySound(galagaAssets.sfxStageStart);
}

void UpdateGameplayScreen(void)
{
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;

    if (IsKeyPressed(KEY_P))
    {
        if (gameState == STATE_PLAYING)
        {
            gameState = STATE_PAUSED;
            return;
        }
        else if (gameState == STATE_PAUSED)
        {
            gameState = STATE_PLAYING;
        }
    }

    if (gameState == STATE_PAUSED) return;

    animTimer += dt;
    formationTimer += dt;

    float starSpeed = (gameState == STATE_STAGE_CLEAR)? 2.4f : 1.0f;
    UpdateStarfield(dt, starSpeed);
    UpdateParticlesAndPopups(dt);

    switch (gameState)
    {
        case STATE_STAGE_INTRO:
        {
            UpdatePlayer(dt);
            UpdateBullets(dt);
            stateTimer -= dt;
            if (stateTimer <= 0.0f) gameState = STATE_PLAYING;
        } break;

        case STATE_PLAYING:
        {
            UpdatePlayer(dt);
            UpdateBullets(dt);
            UpdateEnemies(dt, true);
            CheckCollisions();

            if ((gameState == STATE_PLAYING) && (CountActiveEnemies() == 0))
            {
                gameState = STATE_STAGE_CLEAR;
                stateTimer = 1.3f;
            }
        } break;

        case STATE_PLAYER_RESPAWN:
        {
            UpdateBullets(dt);
            UpdateEnemies(dt, false);

            stateTimer -= dt;
            if ((stateTimer <= 0.0f) && (CountDivingEnemies() == 0))
            {
                for (int i = 0; i < MAX_ENEMY_BULLETS; i++) enemyBullets[i].active = false;
                player.position = (Vector2){ 270.0f, PLAYER_Y };
                player.alive = true;
                player.invulnTimer = 2.2f;
                gameState = STATE_PLAYING;
            }
        } break;

        case STATE_STAGE_CLEAR:
        {
            UpdatePlayer(dt);
            UpdateBullets(dt);
            stateTimer -= dt;
            if (stateTimer <= 0.0f)
            {
                gameStage++;
                SetupWave();
                gameState = STATE_STAGE_INTRO;
                stateTimer = 1.5f;
                PlaySound(galagaAssets.sfxStageStart);
            }
        } break;

        case STATE_GAME_OVER:
        {
            UpdateBullets(dt);
            UpdateEnemies(dt, false);
            stateTimer -= dt;
            if (stateTimer <= 0.0f)
            {
                finishScreen = 1;
            }
        } break;

        default: break;
    }
}

void DrawGameplayScreen(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 6, 8, 18, 255 });
    DrawStarfield();

    // Draw player bullets
    for (int i = 0; i < MAX_PLAYER_BULLETS; i++)
    {
        if (!playerBullets[i].active) continue;
        Vector2 p = playerBullets[i].position;
        DrawRectangle((int)p.x - 2, (int)p.y - 8, 4, 14, SKYBLUE);
        DrawRectangle((int)p.x - 1, (int)p.y - 10, 2, 16, WHITE);
    }

    // Draw enemy bullets
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        if (!enemyBullets[i].active) continue;
        Vector2 p = enemyBullets[i].position;
        DrawCircle((int)p.x, (int)p.y, 4.0f, RED);
        DrawCircle((int)p.x, (int)p.y, 2.0f, YELLOW);
    }

    // Draw enemies
    int animFrame = ((int)(animTimer*4.0f))%2;
    Rectangle src = { 0.0f, 0.0f, 16.0f, 16.0f };
    Vector2 enemyOrigin = { 16.0f, 16.0f };

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy *e = &enemies[i];
        if ((e->state == ENEMY_INACTIVE) || (e->state == ENEMY_WAITING)) continue;

        Texture2D tex = GetEnemyTexture(e, animFrame);
        Rectangle dst = { e->position.x, e->position.y, 32.0f, 32.0f };
        DrawTexturePro(tex, src, dst, enemyOrigin, e->rotation, WHITE);
    }

    // Draw player ship
    if (player.alive)
    {
        bool visible = true;
        if (player.invulnTimer > 0.0f)
        {
            visible = (((int)(player.invulnTimer*16.0f))%2) == 0;
        }

        if (visible)
        {
            Rectangle dst = { player.position.x, player.position.y, 32.0f, 32.0f };
            Vector2 playerOrigin = { 16.0f, 16.0f };
            DrawTexturePro(galagaAssets.playerSprite, src, dst, playerOrigin, 0.0f, WHITE);
        }
    }

    // Draw particles
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active) continue;
        float alpha = particles[i].life/particles[i].maxLife;
        Color col = Fade(particles[i].color, alpha);
        DrawRectangle((int)particles[i].position.x, (int)particles[i].position.y,
                      (int)particles[i].size, (int)particles[i].size, col);
    }

    // Draw score popups
    for (int i = 0; i < MAX_POPUPS; i++)
    {
        if (!popups[i].active) continue;
        float alpha = popups[i].timer/0.75f;
        if (alpha > 1.0f) alpha = 1.0f;
        DrawTextEx(font, TextFormat("%d", popups[i].points),
                   (Vector2){ popups[i].position.x - 14.0f, popups[i].position.y - 8.0f },
                   16.0f, GAME_FONT_SPACING, Fade(popups[i].color, alpha));
    }

    // Banners
    if (gameState == STATE_STAGE_INTRO)
    {
        DrawCenteredBanner(TextFormat("STAGE %d", gameStage), 350, 32, SKYBLUE);
        DrawCenteredBanner("READY", 395, 24, YELLOW);
    }
    else if (gameState == STATE_PLAYER_RESPAWN)
    {
        DrawCenteredBanner("READY", 375, 28, YELLOW);
    }
    else if (gameState == STATE_STAGE_CLEAR)
    {
        DrawCenteredBanner(TextFormat("STAGE %d CLEAR!", gameStage), 365, 30, GREEN);
    }
    else if (gameState == STATE_PAUSED)
    {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));
        DrawCenteredBanner("PAUSED", 350, 40, YELLOW);
        DrawCenteredBanner("PRESS P TO RESUME", 405, 20, LIGHTGRAY);
    }
    else if (gameState == STATE_GAME_OVER)
    {
        DrawCenteredBanner("GAME OVER", 365, 40, RED);
    }

    DrawHUD();
}

void UnloadGameplayScreen(void)
{
}

int FinishGameplayScreen(void)
{
    return finishScreen;
}
