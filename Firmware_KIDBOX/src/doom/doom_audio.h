#pragma once
#include <Arduino.h>
#include <I2S.h>

enum DoomSfxId {
  SFX_NONE = 0,
  SFX_PISTOL,
  SFX_SHOTGUN,
  SFX_DOOR,
  SFX_EXPLOSION,
  SFX_ENEMY_PAIN,
  SFX_ENEMY_DIE,
  SFX_PLAYER_HURT,
  SFX_PICKUP,
  SFX_SECRET_UNLOCK
};

void doomAudioInit();
void doomAudioReset();
void doomAudioPlaySfx(DoomSfxId sfx);
void doomAudioSetMusic(bool enabled);
bool doomAudioIsMusicEnabled();

// Llamado continuamente desde loop1() cuando el estado es STATE_DOOM
void doomAudioRenderBlock(I2S& i2s, int vol, int16_t maxSafeAmp);