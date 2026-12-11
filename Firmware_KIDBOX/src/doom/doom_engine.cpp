#include "doom_engine.h"
#include "doom_assets.h"
#include "doom_audio.h"
#include <math.h>

#define VIEW_W 320
#define VIEW_H 192
#define RAY_COLS 160
#define HUD_Y 192
#define HUD_H 48
#define MAP_SIZE 16
#define MAX_ENTITIES 24
#define DOOM_LEVEL_COUNT 3

enum EntityType {
  ENT_NONE = 0,
  ENT_IMP,
  ENT_CACODEMON,
  ENT_BARREL,
  ENT_MEDKIT,
  ENT_AMMO,
  ENT_FIREBALL
};

struct Entity {
  EntityType type;
  bool active;
  float x, y;
  float vx, vy;
  int hp;
  unsigned long stateTimer;
  int animState; // 0=idle/walk, 1=attack/pain, 2=dying
};

struct DoomLevel {
  const char* name;
  float startX, startY, startAngle;
  uint8_t map[MAP_SIZE][MAP_SIZE];
  uint8_t entCount;
  struct { EntityType type; float x, y; } ents[18];
};

// 3 Niveles clasicos progresivos (1..4 paredes, 5 puerta, 6 salida)
static const DoomLevel LEVELS[DOOM_LEVEL_COUNT] = {
  // E1M1: HANGAR
  {
    "E1M1: HANGAR",
    2.5f, 2.5f, 0.0f,
    {
      {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
      {1,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1},
      {1,0,0,0,0,5,0,0,0,0,0,5,0,0,0,1},
      {1,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1},
      {1,1,1,5,1,1,0,0,2,2,0,1,1,5,1,1},
      {1,0,0,0,0,0,0,0,2,2,0,0,0,0,0,1},
      {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
      {1,0,0,4,0,0,0,0,0,0,0,0,4,0,0,1},
      {1,0,0,4,0,0,0,3,3,0,0,0,4,0,0,1},
      {1,0,0,0,0,0,0,3,3,0,0,0,0,0,0,1},
      {1,1,1,5,1,1,0,0,0,0,1,1,5,1,1,1},
      {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},
      {1,0,0,0,0,5,0,0,0,0,5,0,0,0,0,1},
      {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},
      {1,0,0,0,0,1,0,0,6,0,1,0,0,0,0,1},
      {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    },
    11,
    {
      {ENT_BARREL, 4.2f, 2.5f},
      {ENT_IMP,    8.5f, 2.5f},
      {ENT_AMMO,   9.5f, 1.5f},
      {ENT_IMP,    6.5f, 6.5f},
      {ENT_BARREL, 7.5f, 6.2f},
      {ENT_MEDKIT, 2.5f, 8.5f},
      {ENT_IMP,   13.5f, 7.5f},
      {ENT_AMMO,  14.2f, 13.5f},
      {ENT_IMP,    3.5f, 12.5f},
      {ENT_CACODEMON, 8.5f, 12.5f},
      {ENT_MEDKIT, 7.5f, 13.5f}
    }
  },
  // E1M2: NUCLEAR PLANT
  {
    "E1M2: NUCLEAR",
    2.5f, 13.5f, -1.57f,
    {
      {3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3},
      {3,0,0,0,3,0,0,0,0,0,0,3,0,0,6,3},
      {3,0,0,0,5,0,0,4,4,0,0,5,0,0,0,3},
      {3,0,0,0,3,0,0,4,4,0,0,3,0,0,0,3},
      {3,3,5,3,3,0,0,0,0,0,0,3,3,5,3,3},
      {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
      {3,0,0,3,3,0,0,2,2,0,0,3,3,0,0,3},
      {3,0,0,3,3,0,0,2,2,0,0,3,3,0,0,3},
      {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
      {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
      {3,3,5,3,3,0,0,3,3,0,0,3,3,5,3,3},
      {3,0,0,0,3,0,0,0,0,0,0,3,0,0,0,3},
      {3,0,0,0,5,0,0,0,0,0,0,5,0,0,0,3},
      {3,0,0,0,3,0,0,0,0,0,0,3,0,0,0,3},
      {3,0,0,0,3,0,0,0,0,0,0,3,0,0,0,3},
      {3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3}
    },
    13,
    {
      {ENT_AMMO,    3.2f, 12.2f},
      {ENT_IMP,     2.5f,  8.5f},
      {ENT_BARREL,  4.8f,  8.5f},
      {ENT_CACODEMON, 8.0f, 8.8f},
      {ENT_MEDKIT,  8.0f,  5.5f},
      {ENT_IMP,    13.5f,  8.5f},
      {ENT_AMMO,   13.5f, 13.5f},
      {ENT_IMP,    13.5f, 12.0f},
      {ENT_BARREL,  6.2f,  2.5f},
      {ENT_IMP,     9.8f,  2.5f},
      {ENT_MEDKIT,  2.5f,  2.5f},
      {ENT_CACODEMON, 13.5f, 2.5f},
      {ENT_BARREL, 12.5f,  2.5f}
    }
  },
  // E1M3: HELL CORE
  {
    "E1M3: HELL CORE",
    8.0f, 14.0f, -1.57f,
    {
      {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
      {2,0,0,0,0,0,0,6,0,0,0,0,0,0,0,2},
      {2,0,2,2,0,0,0,0,0,0,0,0,2,2,0,2},
      {2,0,2,2,0,0,2,5,2,0,0,0,2,2,0,2},
      {2,0,0,0,0,0,2,0,2,0,0,0,0,0,0,2},
      {2,0,0,0,0,0,5,0,5,0,0,0,0,0,0,2},
      {2,2,5,2,2,0,2,0,2,0,2,2,5,2,2,2},
      {2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2},
      {2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2},
      {2,0,0,4,0,0,0,0,0,0,0,0,4,0,0,2},
      {2,0,0,4,0,0,0,0,0,0,0,0,4,0,0,2},
      {2,0,0,0,0,0,2,5,2,0,0,0,0,0,0,2},
      {2,0,0,0,0,0,2,0,2,0,0,0,0,0,0,2},
      {2,0,0,0,0,0,2,0,2,0,0,0,0,0,0,2},
      {2,0,0,0,0,0,2,0,2,0,0,0,0,0,0,2},
      {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2}
    },
    15,
    {
      {ENT_AMMO,    7.5f, 13.0f},
      {ENT_MEDKIT,  8.5f, 13.0f},
      {ENT_IMP,     4.5f,  9.5f},
      {ENT_IMP,    11.5f,  9.5f},
      {ENT_BARREL,  8.0f,  8.5f},
      {ENT_CACODEMON, 2.5f, 4.5f},
      {ENT_AMMO,    1.8f,  4.5f},
      {ENT_CACODEMON, 13.5f, 4.5f},
      {ENT_MEDKIT, 14.2f,  4.5f},
      {ENT_IMP,     8.0f,  4.5f},
      {ENT_BARREL,  5.2f,  2.0f},
      {ENT_BARREL, 10.8f,  2.0f},
      {ENT_CACODEMON, 5.5f, 1.5f},
      {ENT_CACODEMON, 10.5f, 1.5f},
      {ENT_AMMO,    8.0f,  2.2f}
    }
  }
};

static TFT_eSPI* tft = nullptr;
static TFT_eSprite* viewBuf = nullptr;
static TFT_eSprite* hudBuf = nullptr;

static uint8_t pinUp, pinDown, pinLeft, pinRight, pinA, pinB, pinSel, pinStart;
static bool prevA = false, prevB = false, prevSel = false, prevStart = false;
static bool prevUp = false, prevDown = false;

static int currentLevelIdx = 0;
static uint8_t worldMap[MAP_SIZE][MAP_SIZE];
static unsigned long doorCloseAt[MAP_SIZE][MAP_SIZE];
static Entity entities[MAX_ENTITIES];

static float playerX = 2.5f;
static float playerY = 2.5f;
static float playerDirX = 1.0f;
static float playerDirY = 0.0f;
static float planeX = 0.0f;
static float planeY = 0.66f;

static int playerHp = 100;
static int playerAmmo = 40;
static int playerWeapon = 0; // 0 = Pistola, 1 = Escopeta
static int killCount = 0;
static int totalEnemies = 0;

static unsigned long weaponCooldownUntil = 0;
static unsigned long muzzleFlashUntil = 0;
static unsigned long redTintUntil = 0;
static unsigned long goldTintUntil = 0;
static unsigned long faceGrinUntil = 0;
static int faceLookDir = 0; // -1, 0, 1
static unsigned long nextFaceLookMs = 0;

static bool hudDirty = true;
static bool doomPaused = false;
static int doomPauseCursor = 0;
static int doomStatusScreen = 0; // 0=playing, 1=dead, 2=level_clear, 3=victory_all
static unsigned long lastFrameMs = 0;
static float zBuffer[RAY_COLS];

static inline uint16_t shadeColor565(uint16_t col, float dist, bool flashBoost) {
  float factor = 1.0f / (1.0f + dist * dist * 0.055f);
  if (flashBoost) factor = min(1.25f, factor + 0.35f);
  if (factor < 0.14f) factor = 0.14f;
  if (factor > 1.0f) factor = 1.0f;

  uint8_t r = (col >> 11) & 0x1F;
  uint8_t g = (col >> 5) & 0x3F;
  uint8_t b = col & 0x1F;

  r = (uint8_t)(r * factor);
  g = (uint8_t)(g * factor);
  b = (uint8_t)(b * factor);
  return (r << 11) | (g << 5) | b;
}

static void setPlayerAngle(float rad) {
  playerDirX = cosf(rad);
  playerDirY = sinf(rad);
  planeX = -playerDirY * 0.66f;
  planeY =  playerDirX * 0.66f;
}

static void loadDoomLevel(int idx, bool resetStats) {
  currentLevelIdx = idx % DOOM_LEVEL_COUNT;
  const DoomLevel& lv = LEVELS[currentLevelIdx];

  for (int y = 0; y < MAP_SIZE; y++) {
    for (int x = 0; x < MAP_SIZE; x++) {
      worldMap[y][x] = lv.map[y][x];
      doorCloseAt[y][x] = 0;
    }
  }

  playerX = lv.startX;
  playerY = lv.startY;
  setPlayerAngle(lv.startAngle);

  if (resetStats) {
    playerHp = 100;
    playerAmmo = 45;
    playerWeapon = 0;
  } else {
    playerHp = min(100, playerHp + 25);
    playerAmmo = max(playerAmmo, 25);
  }

  killCount = 0;
  totalEnemies = 0;
  for (int i = 0; i < MAX_ENTITIES; i++) {
    entities[i].active = false;
  }

  for (int i = 0; i < lv.entCount && i < MAX_ENTITIES; i++) {
    entities[i].type = lv.ents[i].type;
    entities[i].active = true;
    entities[i].x = lv.ents[i].x;
    entities[i].y = lv.ents[i].y;
    entities[i].vx = 0;
    entities[i].vy = 0;
    entities[i].stateTimer = 0;
    entities[i].animState = 0;

    if (entities[i].type == ENT_IMP) {
      entities[i].hp = 35;
      totalEnemies++;
    } else if (entities[i].type == ENT_CACODEMON) {
      entities[i].hp = 75;
      totalEnemies++;
    } else if (entities[i].type == ENT_BARREL) {
      entities[i].hp = 20;
    } else {
      entities[i].hp = 1;
    }
  }

  doomStatusScreen = 0;
  doomPaused = false;
  muzzleFlashUntil = 0;
  redTintUntil = 0;
  goldTintUntil = 0;
  hudDirty = true;
  lastFrameMs = millis();
}

static bool canWalkTo(float nx, float ny, float radius) {
  int minX = (int)(nx - radius);
  int maxX = (int)(nx + radius);
  int minY = (int)(ny - radius);
  int maxY = (int)(ny + radius);
  if (minX < 0 || maxX >= MAP_SIZE || minY < 0 || maxY >= MAP_SIZE) return false;

  for (int y = minY; y <= maxY; y++) {
    for (int x = minX; x <= maxX; x++) {
      if (worldMap[y][x] != 0) return false;
    }
  }
  return true;
}

static bool hasLineOfSight(float x0, float y0, float x1, float y1) {
  float dx = x1 - x0;
  float dy = y1 - y0;
  float dist = sqrtf(dx * dx + dy * dy);
  int steps = (int)(dist * 4.0f) + 1;
  for (int i = 1; i < steps; i++) {
    float t = (float)i / (float)steps;
    int mx = (int)(x0 + dx * t);
    int my = (int)(y0 + dy * t);
    if (mx >= 0 && mx < MAP_SIZE && my >= 0 && my < MAP_SIZE) {
      if (worldMap[my][mx] != 0) return false;
    }
  }
  return true;
}

static void spawnFireball(float sx, float sy, float tx, float ty) {
  for (int i = 0; i < MAX_ENTITIES; i++) {
    if (!entities[i].active) {
      float dx = tx - sx;
      float dy = ty - sy;
      float len = max(0.01f, sqrtf(dx * dx + dy * dy));
      entities[i].type = ENT_FIREBALL;
      entities[i].active = true;
      entities[i].x = sx + (dx / len) * 0.4f;
      entities[i].y = sy + (dy / len) * 0.4f;
      entities[i].vx = (dx / len) * 4.2f;
      entities[i].vy = (dy / len) * 4.2f;
      entities[i].hp = 1;
      entities[i].stateTimer = millis() + 2500;
      return;
    }
  }
}

static void triggerBarrelExplosion(int idx) {
  float bx = entities[idx].x;
  float by = entities[idx].y;
  entities[idx].active = false;
  doomAudioPlaySfx(SFX_EXPLOSION);
  goldTintUntil = millis() + 120;

  // Dano en area a enemigos y jugador
  for (int j = 0; j < MAX_ENTITIES; j++) {
    if (!entities[j].active || j == idx) continue;
    float dx = entities[j].x - bx;
    float dy = entities[j].y - by;
    float d2 = dx * dx + dy * dy;
    if (d2 < 3.2f) {
      if (entities[j].type == ENT_IMP || entities[j].type == ENT_CACODEMON) {
        entities[j].hp -= 65;
        entities[j].animState = 1;
        entities[j].stateTimer = millis() + 180;
        if (entities[j].hp <= 0) {
          entities[j].active = false;
          killCount++;
          hudDirty = true;
        }
      }
    }
  }

  float pdx = playerX - bx;
  float pdy = playerY - by;
  if (pdx * pdx + pdy * pdy < 2.2f) {
    playerHp = max(0, playerHp - 25);
    redTintUntil = millis() + 220;
    hudDirty = true;
    if (playerHp == 0) doomStatusScreen = 1;
  }
}

static void fireWeapon() {
  unsigned long now = millis();
  if (now < weaponCooldownUntil) return;

  if (playerWeapon == 1 && playerAmmo < 2) {
    playerWeapon = 0; // Vuelve automatico a pistola si faltan cartuchos
    hudDirty = true;
  }

  if (playerWeapon == 0) {
    if (playerAmmo <= 0) {
      doomAudioPlaySfx(SFX_DOOR);
      weaponCooldownUntil = now + 200;
      return;
    }
    playerAmmo--;
    weaponCooldownUntil = now + 220;
    muzzleFlashUntil = now + 85;
    doomAudioPlaySfx(SFX_PISTOL);
  } else {
    playerAmmo -= 2;
    weaponCooldownUntil = now + 680;
    muzzleFlashUntil = now + 125;
    doomAudioPlaySfx(SFX_SHOTGUN);
  }
  hudDirty = true;

  float spreadLimit = (playerWeapon == 0) ? 0.08f : 0.24f;
  int maxTargets = (playerWeapon == 0) ? 1 : 3;
  int baseDamage = (playerWeapon == 0) ? 20 : 55;
  int hits = 0;

  for (int i = 0; i < MAX_ENTITIES && hits < maxTargets; i++) {
    if (!entities[i].active) continue;
    if (entities[i].type != ENT_IMP && entities[i].type != ENT_CACODEMON && entities[i].type != ENT_BARREL) continue;

    float dx = entities[i].x - playerX;
    float dy = entities[i].y - playerY;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > 11.0f || dist < 0.1f) continue;

    float dot = (dx * playerDirX + dy * playerDirY) / dist;
    if (dot > (1.0f - spreadLimit) && hasLineOfSight(playerX, playerY, entities[i].x, entities[i].y)) {
      hits++;
      if (entities[i].type == ENT_BARREL) {
        triggerBarrelExplosion(i);
      } else {
        entities[i].hp -= baseDamage;
        entities[i].animState = 1;
        entities[i].stateTimer = now + 160;
        if (entities[i].hp <= 0) {
          entities[i].active = false;
          killCount++;
          hudDirty = true;
          doomAudioPlaySfx(SFX_ENEMY_DIE);
        } else {
          doomAudioPlaySfx(SFX_ENEMY_PAIN);
        }
      }
    }
  }
}

static void interactFront() {
  for (float step = 0.7f; step <= 1.6f; step += 0.45f) {
    int tx = (int)(playerX + playerDirX * step);
    int ty = (int)(playerY + playerDirY * step);
    if (tx >= 0 && tx < MAP_SIZE && ty >= 0 && ty < MAP_SIZE) {
      uint8_t tile = worldMap[ty][tx];
      if (tile == 5) {
        worldMap[ty][tx] = 0;
        doorCloseAt[ty][tx] = millis() + 4500;
        doomAudioPlaySfx(SFX_DOOR);
        return;
      } else if (tile == 6) {
        doomAudioPlaySfx(SFX_PICKUP);
        if (currentLevelIdx + 1 < DOOM_LEVEL_COUNT) {
          doomStatusScreen = 2;
        } else {
          doomStatusScreen = 3;
        }
        return;
      }
    }
  }
}

static void updateSimulation(float dt, unsigned long now) {
  // Cerrar puertas automaticas si no hay nadie encima
  for (int y = 0; y < MAP_SIZE; y++) {
    for (int x = 0; x < MAP_SIZE; x++) {
      if (doorCloseAt[y][x] > 0 && now >= doorCloseAt[y][x]) {
        bool blocked = ((int)playerX == x && (int)playerY == y);
        for (int i = 0; i < MAX_ENTITIES && !blocked; i++) {
          if (entities[i].active && (int)entities[i].x == x && (int)entities[i].y == y) blocked = true;
        }
        if (!blocked) {
          worldMap[y][x] = 5;
          doorCloseAt[y][x] = 0;
          doomAudioPlaySfx(SFX_DOOR);
        } else {
          doorCloseAt[y][x] = now + 1000;
        }
      }
    }
  }

  // Movimiento continuo del jugador
  float moveSpeed = 3.2f * dt;
  float rotSpeed  = 2.35f * dt;

  if (digitalRead(pinUp) == LOW) {
    float nx = playerX + playerDirX * moveSpeed;
    float ny = playerY + playerDirY * moveSpeed;
    if (canWalkTo(nx, playerY, 0.24f)) playerX = nx;
    if (canWalkTo(playerX, ny, 0.24f)) playerY = ny;
  }
  if (digitalRead(pinDown) == LOW) {
    float nx = playerX - playerDirX * moveSpeed;
    float ny = playerY - playerDirY * moveSpeed;
    if (canWalkTo(nx, playerY, 0.24f)) playerX = nx;
    if (canWalkTo(playerX, ny, 0.24f)) playerY = ny;
  }
  if (digitalRead(pinLeft) == LOW) {
    float oldDirX = playerDirX;
    playerDirX = playerDirX * cosf(-rotSpeed) - playerDirY * sinf(-rotSpeed);
    playerDirY = oldDirX * sinf(-rotSpeed) + playerDirY * cosf(-rotSpeed);
    float oldPlaneX = planeX;
    planeX = planeX * cosf(-rotSpeed) - planeY * sinf(-rotSpeed);
    planeY = oldPlaneX * sinf(-rotSpeed) + planeY * cosf(-rotSpeed);
  }
  if (digitalRead(pinRight) == LOW) {
    float oldDirX = playerDirX;
    playerDirX = playerDirX * cosf(rotSpeed) - playerDirY * sinf(rotSpeed);
    playerDirY = oldDirX * sinf(rotSpeed) + playerDirY * cosf(rotSpeed);
    float oldPlaneX = planeX;
    planeX = planeX * cosf(rotSpeed) - planeY * sinf(rotSpeed);
    planeY = oldPlaneX * sinf(rotSpeed) + planeY * cosf(rotSpeed);
  }
  if (digitalRead(pinA) == LOW) {
    fireWeapon();
  }

  // Actualizar entidades (Items, Enemigos, Bolas de fuego)
  for (int i = 0; i < MAX_ENTITIES; i++) {
    if (!entities[i].active) continue;

    float dx = playerX - entities[i].x;
    float dy = playerY - entities[i].y;
    float dist = sqrtf(dx * dx + dy * dy);

    if (entities[i].type == ENT_MEDKIT) {
      if (dist < 0.55f && playerHp < 100) {
        playerHp = min(100, playerHp + 25);
        entities[i].active = false;
        goldTintUntil = now + 110;
        faceGrinUntil = now + 900;
        hudDirty = true;
        doomAudioPlaySfx(SFX_PICKUP);
      }
    }
    else if (entities[i].type == ENT_AMMO) {
      if (dist < 0.55f) {
        playerAmmo = min(99, playerAmmo + 16);
        entities[i].active = false;
        goldTintUntil = now + 110;
        faceGrinUntil = now + 900;
        hudDirty = true;
        doomAudioPlaySfx(SFX_PICKUP);
      }
    }
    else if (entities[i].type == ENT_FIREBALL) {
      entities[i].x += entities[i].vx * dt;
      entities[i].y += entities[i].vy * dt;
      int mx = (int)entities[i].x;
      int my = (int)entities[i].y;
      if (mx < 0 || mx >= MAP_SIZE || my < 0 || my >= MAP_SIZE || worldMap[my][mx] != 0 || now >= entities[i].stateTimer) {
        entities[i].active = false;
      } else if (dist < 0.42f) {
        entities[i].active = false;
        playerHp = max(0, playerHp - 12);
        redTintUntil = now + 200;
        hudDirty = true;
        doomAudioPlaySfx(SFX_PLAYER_HURT);
        if (playerHp == 0) doomStatusScreen = 1;
      }
    }
    else if (entities[i].type == ENT_IMP || entities[i].type == ENT_CACODEMON) {
      if (entities[i].animState == 1 && now >= entities[i].stateTimer) {
        entities[i].animState = 0;
      }
      if (dist < 9.5f && hasLineOfSight(entities[i].x, entities[i].y, playerX, playerY)) {
        float spd = (entities[i].type == ENT_IMP) ? 1.35f : 1.05f;
        if (dist > 1.2f) {
          float nx = entities[i].x + (dx / dist) * spd * dt;
          float ny = entities[i].y + (dy / dist) * spd * dt;
          if (canWalkTo(nx, entities[i].y, 0.25f)) entities[i].x = nx;
          if (canWalkTo(entities[i].x, ny, 0.25f)) entities[i].y = ny;
        }
        if (now >= entities[i].stateTimer) {
          if (dist < 1.15f) {
            // Ataque cuerpo a cuerpo
            playerHp = max(0, playerHp - 10);
            redTintUntil = now + 180;
            hudDirty = true;
            doomAudioPlaySfx(SFX_PLAYER_HURT);
            entities[i].stateTimer = now + 1100;
            if (playerHp == 0) doomStatusScreen = 1;
          } else {
            // Disparo de bola de fuego
            spawnFireball(entities[i].x, entities[i].y, playerX, playerY);
            entities[i].stateTimer = now + ((entities[i].type == ENT_IMP) ? 1800 : 1450);
          }
        }
      }
    }
  }

  // Mirada aleatoria del rostro HUD
  if (now >= nextFaceLookMs) {
    faceLookDir = random(-1, 2);
    nextFaceLookMs = now + random(900, 2200);
    hudDirty = true;
  }
}

static void render3DView(unsigned long now) {
  bool flashBoost = (now < muzzleFlashUntil);

  // Techo oscuro y suelo con degradado de profundidad
  viewBuf->fillRect(0, 0, VIEW_W, VIEW_H / 2, flashBoost ? 0x39E7 : 0x18E3);
  for (int y = VIEW_H / 2; y < VIEW_H; y++) {
    int shade = map(y, VIEW_H / 2, VIEW_H, 18, 68);
    if (flashBoost) shade += 22;
    uint16_t floorCol = viewBuf->color565(shade, (shade * 4) / 5, (shade * 3) / 5);
    viewBuf->drawFastHLine(0, y, VIEW_W, floorCol);
  }

  // 1. Raycasting de paredes (160 columnas dobles)
  for (int x = 0; x < RAY_COLS; x++) {
    float cameraX = 2.0f * x / (float)RAY_COLS - 1.0f;
    float rayDirX = playerDirX + planeX * cameraX;
    float rayDirY = playerDirY + planeY * cameraX;

    int mapX = (int)playerX;
    int mapY = (int)playerY;

    float deltaDistX = (rayDirX == 0.0f) ? 1e30f : fabsf(1.0f / rayDirX);
    float deltaDistY = (rayDirY == 0.0f) ? 1e30f : fabsf(1.0f / rayDirY);
    float sideDistX, sideDistY;
    int stepX, stepY;

    if (rayDirX < 0) { stepX = -1; sideDistX = (playerX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0f - playerX) * deltaDistX; }

    if (rayDirY < 0) { stepY = -1; sideDistY = (playerY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0f - playerY) * deltaDistY; }

    int hit = 0;
    int side = 0;
    uint8_t wallType = 1;

    while (hit == 0) {
      if (sideDistX < sideDistY) {
        sideDistX += deltaDistX;
        mapX += stepX;
        side = 0;
      } else {
        sideDistY += deltaDistY;
        mapY += stepY;
        side = 1;
      }
      if (mapX < 0 || mapX >= MAP_SIZE || mapY < 0 || mapY >= MAP_SIZE) {
        hit = 1;
        wallType = 1;
      } else if (worldMap[mapY][mapX] > 0) {
        hit = 1;
        wallType = worldMap[mapY][mapX];
      }
    }

    float perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
    if (perpWallDist < 0.08f) perpWallDist = 0.08f;
    zBuffer[x] = perpWallDist;

    int lineHeight = (int)(VIEW_H / perpWallDist);
    int drawStart = max(0, -lineHeight / 2 + VIEW_H / 2);
    int drawEnd   = min(VIEW_H - 1, lineHeight / 2 + VIEW_H / 2);

    float wallX = (side == 0) ? (playerY + perpWallDist * rayDirY) : (playerX + perpWallDist * rayDirX);
    wallX -= floorf(wallX);
    int texX = (int)(wallX * 16.0f) & 15;
    if ((side == 0 && rayDirX > 0) || (side == 1 && rayDirY < 0)) texX = 15 - texX;

    float stepTex = 16.0f / (float)lineHeight;
    float texPos = (drawStart - VIEW_H / 2 + lineHeight / 2) * stepTex;
    int sx = x * 2;

    for (int y = drawStart; y <= drawEnd; y++) {
      int texY = ((int)texPos) & 15;
      texPos += stepTex;
      uint16_t col = sampleWallTexel(wallType, texX, texY, side == 1);
      col = shadeColor565(col, perpWallDist, flashBoost);
      viewBuf->drawPixel(sx, y, col);
      viewBuf->drawPixel(sx + 1, y, col);
    }
  }

  // 2. Ordenar sprites de mas lejano a mas cercano
  int order[MAX_ENTITIES];
  float distSq[MAX_ENTITIES];
  int sprCount = 0;
  for (int i = 0; i < MAX_ENTITIES; i++) {
    if (!entities[i].active) continue;
    float dx = entities[i].x - playerX;
    float dy = entities[i].y - playerY;
    order[sprCount] = i;
    distSq[sprCount] = dx * dx + dy * dy;
    sprCount++;
  }
  for (int i = 0; i < sprCount - 1; i++) {
    for (int j = i + 1; j < sprCount; j++) {
      if (distSq[j] > distSq[i]) {
        float td = distSq[i]; distSq[i] = distSq[j]; distSq[j] = td;
        int ti = order[i]; order[i] = order[j]; order[j] = ti;
      }
    }
  }

  // 3. Renderizar sprites con Z-Buffer
  float invDet = 1.0f / (planeX * playerDirY - playerDirX * planeY);
  for (int s = 0; s < sprCount; s++) {
    const Entity& ent = entities[order[s]];
    float spriteX = ent.x - playerX;
    float spriteY = ent.y - playerY;

    float transformX = invDet * (playerDirY * spriteX - playerDirX * spriteY);
    float transformY = invDet * (-planeY * spriteX + planeX * spriteY);
    if (transformY <= 0.15f) continue;

    int spriteScreenX = (int)((RAY_COLS / 2.0f) * (1.0f + transformX / transformY));
    int spriteHeight = abs((int)(VIEW_H / transformY));
    int spriteWidth  = spriteHeight;

    int drawStartY = max(0, -spriteHeight / 2 + VIEW_H / 2);
    int drawEndY   = min(VIEW_H - 1, spriteHeight / 2 + VIEW_H / 2);
    int drawStartX = max(0, -spriteWidth / 2 + spriteScreenX);
    int drawEndX   = min(RAY_COLS - 1, spriteWidth / 2 + spriteScreenX);

    const uint8_t (*sprGrid)[16] = SPRITE_IMP;
    if (ent.type == ENT_CACODEMON) sprGrid = SPRITE_CACO;
    else if (ent.type == ENT_BARREL) sprGrid = SPRITE_BARREL;
    else if (ent.type == ENT_MEDKIT) sprGrid = SPRITE_MEDKIT;
    else if (ent.type == ENT_AMMO) sprGrid = SPRITE_AMMO;
    else if (ent.type == ENT_FIREBALL) sprGrid = SPRITE_FIREBALL;

    for (int stripe = drawStartX; stripe <= drawEndX; stripe++) {
      if (transformY >= zBuffer[stripe]) continue;
      int texX = ((stripe - (-spriteWidth / 2 + spriteScreenX)) * 16) / max(1, spriteWidth);
      if (texX < 0 || texX >= 16) continue;
      int sx = stripe * 2;

      for (int y = drawStartY; y <= drawEndY; y++) {
        int d = y - VIEW_H / 2 + spriteHeight / 2;
        int texY = (d * 16) / max(1, spriteHeight);
        if (texY < 0 || texY >= 16) continue;
        uint8_t palIdx = sprGrid[texY][texX];
        if (palIdx == 0) continue;

        uint16_t col = (ent.animState == 1) ? 0xFFFF : DOOM_PAL[palIdx];
        if (ent.type != ENT_FIREBALL) {
          col = shadeColor565(col, transformY, flashBoost);
        }
        viewBuf->drawPixel(sx, y, col);
        viewBuf->drawPixel(sx + 1, y, col);
      }
    }
  }

  // 4. Arma en primera persona + fogonazo
  int bobX = (int)(sinf(now * 0.01f) * ((digitalRead(pinUp) == LOW || digitalRead(pinDown) == LOW) ? 5.0f : 1.0f));
  int bobY = (int)(fabsf(cosf(now * 0.01f)) * ((digitalRead(pinUp) == LOW || digitalRead(pinDown) == LOW) ? 4.0f : 0.0f));
  int recoil = (now < weaponCooldownUntil) ? 6 : 0;
  int wx = 160 + bobX;
  int wy = VIEW_H + bobY + recoil;

  if (now < muzzleFlashUntil) {
    viewBuf->fillCircle(wx, wy - 56, 18, 0xFBE0);
    viewBuf->fillCircle(wx, wy - 56, 10, 0xFFFF);
  }

  if (playerWeapon == 0) {
    // Pistola UAC
    viewBuf->fillRect(wx - 8, wy - 50, 16, 26, 0x52AA);
    viewBuf->fillRect(wx - 5, wy - 50, 10, 22, 0xAD55);
    viewBuf->fillRect(wx - 3, wy - 52, 6, 4, 0x18E3);
    viewBuf->fillRect(wx - 11, wy - 24, 22, 24, 0x9A60); // Guante
  } else {
    // Escopeta de combate
    viewBuf->fillRect(wx - 6, wy - 64, 12, 34, 0x39E7);
    viewBuf->fillRect(wx - 3, wy - 64, 6, 30, 0x8410);
    viewBuf->fillRect(wx - 9, wy - 36, 18, 16, 0x6180); // Guardamanos madera
    viewBuf->fillRect(wx - 12, wy - 20, 24, 20, 0x9A60);
  }

  // Mira central minimalista
  viewBuf->drawFastHLine(156, VIEW_H / 2, 9, 0x2FE4);
  viewBuf->drawFastVLine(160, VIEW_H / 2 - 4, 9, 0x2FE4);

  // Tintes de pantalla por dano o recogida
  if (now < redTintUntil) {
    viewBuf->drawRect(0, 0, VIEW_W, VIEW_H, 0xE000);
    viewBuf->drawRect(1, 1, VIEW_W - 2, VIEW_H - 2, 0xE000);
    viewBuf->drawRect(2, 2, VIEW_W - 4, VIEW_H - 4, 0xE000);
  } else if (now < goldTintUntil) {
    viewBuf->drawRect(0, 0, VIEW_W, VIEW_H, 0xFBE0);
    viewBuf->drawRect(1, 1, VIEW_W - 2, VIEW_H - 2, 0xFBE0);
  }

  // Overlays internos (Pausa o Fin de Nivel)
  if (doomPaused) {
    viewBuf->fillRoundRect(56, 28, 208, 136, 6, 0x18E3);
    viewBuf->drawRoundRect(56, 28, 208, 136, 6, 0xE000);
    viewBuf->setTextDatum(MC_DATUM);
    viewBuf->setTextSize(2);
    viewBuf->setTextColor(0xE000);
    viewBuf->drawString("DOOM PAUSE", 160, 48);

    const char* items[4] = {
      "Continuar",
      "Reiniciar Nivel",
      doomAudioIsMusicEnabled() ? "Musica E1M1: ON" : "Musica E1M1: OFF",
      "Salir a KIDBOX"
    };
    viewBuf->setTextSize(1);
    for (int i = 0; i < 4; i++) {
      int iy = 76 + i * 20;
      bool sel = (doomPauseCursor == i);
      if (sel) {
        viewBuf->fillRoundRect(72, iy - 7, 176, 16, 3, 0x6000);
        viewBuf->drawRoundRect(72, iy - 7, 176, 16, 3, 0xFBE0);
      }
      viewBuf->setTextColor(sel ? 0xFBE0 : 0xFFFF);
      viewBuf->drawString(items[i], 160, iy + 1);
    }
  } else if (doomStatusScreen > 0) {
    viewBuf->fillRoundRect(42, 42, 236, 108, 6, 0x18E3);
    viewBuf->drawRoundRect(42, 42, 236, 108, 6, (doomStatusScreen == 1) ? 0xE000 : 0xFBE0);
    viewBuf->setTextDatum(MC_DATUM);
    viewBuf->setTextSize(2);
    if (doomStatusScreen == 1) {
      viewBuf->setTextColor(0xE000);
      viewBuf->drawString("HAS CAIDO!", 160, 68);
    } else if (doomStatusScreen == 2) {
      viewBuf->setTextColor(0x2FE4);
      viewBuf->drawString("NIVEL COMPLETADO!", 160, 68);
    } else {
      viewBuf->setTextColor(0xFBE0);
      viewBuf->drawString("INFIERNO DOMINADO!", 160, 68);
    }
    char stats[40];
    snprintf(stats, sizeof(stats), "Enemigos: %d / %d", killCount, totalEnemies);
    viewBuf->setTextSize(1);
    viewBuf->setTextColor(0xFFFF);
    viewBuf->drawString(stats, 160, 98);
    viewBuf->setTextColor(0xFBE0);
    viewBuf->drawString("Pulsa A para continuar", 160, 124);
  }

  viewBuf->pushSprite(0, 0);
}

static void renderStatusBarHUD(unsigned long now) {
  hudBuf->fillScreen(0x4208);
  hudBuf->drawFastHLine(0, 0, 320, 0xAD55);
  hudBuf->drawFastHLine(0, 47, 320, 0x18E3);

  // Cajas biseladas clasicas
  const int boxX[4] = {6, 76, 184, 254};
  const int boxW[4] = {64, 62, 64, 60};
  for (int i = 0; i < 4; i++) {
    hudBuf->fillRect(boxX[i], 4, boxW[i], 40, 0x2945);
    hudBuf->drawRect(boxX[i], 4, boxW[i], 40, 0x18E3);
  }

  char buf[16];
  hudBuf->setTextDatum(MC_DATUM);

  // AMMO
  hudBuf->setTextSize(2);
  hudBuf->setTextColor(0xE000);
  snprintf(buf, sizeof(buf), "%d", playerAmmo);
  hudBuf->drawString(buf, 38, 18);
  hudBuf->setTextSize(1);
  hudBuf->setTextColor(0xAD55);
  hudBuf->drawString("AMMO", 38, 36);

  // HEALTH
  hudBuf->setTextSize(2);
  hudBuf->setTextColor(playerHp <= 25 ? 0xE000 : 0xFBE0);
  snprintf(buf, sizeof(buf), "%d%%", playerHp);
  hudBuf->drawString(buf, 107, 18);
  hudBuf->setTextSize(1);
  hudBuf->setTextColor(0xAD55);
  hudBuf->drawString("SALUD", 107, 36);

  // Rostro central del Doomguy (32x32)
  hudBuf->fillRect(142, 4, 36, 40, 0x18E3);
  hudBuf->drawRect(142, 4, 36, 40, 0xAD55);
  int fx = 144 + faceLookDir;
  int fy = 8;
  for (int r = 0; r < 16; r++) {
    for (int c = 0; c < 16; c++) {
      uint8_t p = DOOMGUY_FACE[r][c];
      if (p == 0) continue;
      uint16_t col = DOOM_PAL[p];
      if (now < faceGrinUntil && r == 10 && c >= 5 && c <= 10) col = 0xFBE0;
      if (playerHp < 45 && r == 11 && c == 7) col = 0xE000; // Sangre en labio
      hudBuf->fillRect(fx + c * 2, fy + r * 2, 2, 2, col);
    }
  }

  // ARMS (1=Pistola, 2=Escopeta)
  hudBuf->setTextSize(2);
  hudBuf->setTextColor(playerWeapon == 0 ? 0xFBE0 : 0x52AA);
  hudBuf->drawString("1", 204, 18);
  hudBuf->setTextColor(playerWeapon == 1 ? 0xFBE0 : 0x52AA);
  hudBuf->drawString("2", 228, 18);
  hudBuf->setTextSize(1);
  hudBuf->setTextColor(0xAD55);
  hudBuf->drawString("ARMA", 216, 36);

  // LEVEL / KILLS
  hudBuf->setTextSize(2);
  hudBuf->setTextColor(0x2FE4);
  snprintf(buf, sizeof(buf), "M%d", currentLevelIdx + 1);
  hudBuf->drawString(buf, 284, 18);
  hudBuf->setTextSize(1);
  hudBuf->setTextColor(0xAD55);
  snprintf(buf, sizeof(buf), "%d/%d", killCount, totalEnemies);
  hudBuf->drawString(buf, 284, 36);

  hudBuf->pushSprite(0, HUD_Y);
}

void doomEnter(TFT_eSPI* tftPtr, uint8_t upPin, uint8_t downPin, uint8_t leftPin,
               uint8_t rightPin, uint8_t aPin, uint8_t bPin, uint8_t selPin, uint8_t startPin) {
  tft = tftPtr;
  pinUp = upPin;
  pinDown = downPin;
  pinLeft = leftPin;
  pinRight = rightPin;
  pinA = aPin;
  pinB = bPin;
  pinSel = selPin;
  pinStart = startPin;

  if (!viewBuf) {
    viewBuf = new TFT_eSprite(tft);
    viewBuf->setColorDepth(16);
    viewBuf->createSprite(VIEW_W, VIEW_H);
  }
  if (!hudBuf) {
    hudBuf = new TFT_eSprite(tft);
    hudBuf->setColorDepth(16);
    hudBuf->createSprite(VIEW_W, HUD_H);
  }

  prevA = prevB = prevSel = prevStart = prevUp = prevDown = true;
  doomAudioReset();
  doomAudioPlaySfx(SFX_SECRET_UNLOCK);
  loadDoomLevel(0, true);
}

void doomExit() {
  if (viewBuf) {
    viewBuf->deleteSprite();
    delete viewBuf;
    viewBuf = nullptr;
  }
  if (hudBuf) {
    hudBuf->deleteSprite();
    delete hudBuf;
    hudBuf = nullptr;
  }
}

bool doomTick() {
  unsigned long now = millis();
  float dt = (now - lastFrameMs) / 1000.0f;
  lastFrameMs = now;
  if (dt > 0.08f) dt = 0.08f;
  if (dt < 0.005f) dt = 0.005f;

  bool curA = (digitalRead(pinA) == LOW);
  bool curB = (digitalRead(pinB) == LOW);
  bool curSel = (digitalRead(pinSel) == LOW);
  bool curStart = (digitalRead(pinStart) == LOW);
  bool curUp = (digitalRead(pinUp) == LOW);
  bool curDown = (digitalRead(pinDown) == LOW);

  bool edgeA = curA && !prevA;
  bool edgeB = curB && !prevB;
  bool edgeSel = curSel && !prevSel;
  bool edgeStart = curStart && !prevStart;
  bool edgeUp = curUp && !prevUp;
  bool edgeDown = curDown && !prevDown;

  prevA = curA; prevB = curB; prevSel = curSel; prevStart = curStart;
  prevUp = curUp; prevDown = curDown;

  if (doomPaused) {
    if (edgeStart || edgeB) {
      doomPaused = false;
    } else if (edgeDown) {
      doomPauseCursor = (doomPauseCursor + 1) % 4;
      doomAudioPlaySfx(SFX_PICKUP);
    } else if (edgeUp) {
      doomPauseCursor = (doomPauseCursor + 3) % 4;
      doomAudioPlaySfx(SFX_PICKUP);
    } else if (edgeA) {
      if (doomPauseCursor == 0) {
        doomPaused = false;
      } else if (doomPauseCursor == 1) {
        loadDoomLevel(currentLevelIdx, true);
      } else if (doomPauseCursor == 2) {
        doomAudioSetMusic(!doomAudioIsMusicEnabled());
      } else if (doomPauseCursor == 3) {
        doomExit();
        return false;
      }
    }
  } else if (doomStatusScreen > 0) {
    if (edgeA) {
      if (doomStatusScreen == 1) loadDoomLevel(currentLevelIdx, true);
      else if (doomStatusScreen == 2) loadDoomLevel(currentLevelIdx + 1, false);
      else loadDoomLevel(0, true);
    }
  } else {
    if (edgeStart) {
      doomPaused = true;
      doomPauseCursor = 0;
    } else {
      if (edgeB) interactFront();
      if (edgeSel) {
        playerWeapon = 1 - playerWeapon;
        hudDirty = true;
        doomAudioPlaySfx(SFX_PICKUP);
      }
      updateSimulation(dt, now);
    }
  }

  render3DView(now);
  if (hudDirty) {
    hudDirty = false;
    renderStatusBarHUD(now);
  }
  return true;
}