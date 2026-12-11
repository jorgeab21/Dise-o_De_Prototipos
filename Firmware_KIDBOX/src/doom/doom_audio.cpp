#include "doom_audio.h"

#define DOOM_SAMPLE_RATE 44100

struct NoteStep {
  uint16_t freq;
  uint16_t ms;
};

// Riff principal de E1M1 ("At Doom's Gate") en Mi menor
static const NoteStep E1M1_SEQ[] = {
  // Frase 1: riff clasico con nota pedal en E2 (82 Hz)
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {165, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {147, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {131, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {117, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {123, 130}, {0, 15}, {131, 130}, {0, 15},

  // Frase 2: remate sostenido en Bb2 (117 Hz)
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {165, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {147, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {131, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {117, 460}, {0, 40},

  // Frase 3: repeticion con subida aguda
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {165, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {147, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {131, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {117, 130}, {0, 15},
  {82, 115}, {0, 15}, {82, 115}, {0, 15}, {123, 130}, {0, 15}, {131, 130}, {0, 15},

  // Frase 4: cierre agresivo en A2 -> G2 -> E2
  {110, 115}, {0, 15}, {110, 115}, {0, 15}, {220, 130}, {0, 15},
  {110, 115}, {0, 15}, {110, 115}, {0, 15}, {196, 130}, {0, 15},
  {98,  115}, {0, 15}, {98,  115}, {0, 15}, {175, 130}, {0, 15},
  {82,  360}, {0, 60}
};

static const int E1M1_LEN = sizeof(E1M1_SEQ) / sizeof(E1M1_SEQ[0]);

static volatile bool musicEnabled = true;
static volatile DoomSfxId pendingSfx = SFX_NONE;

// Estado interno del sintetizador en Core 1
static int seqIdx = 0;
static int seqSamplesLeft = 0;
static uint32_t phaseBass = 0;
static uint32_t phaseLead = 0;

static DoomSfxId activeSfx = SFX_NONE;
static int sfxTotalSamples = 0;
static int sfxElapsedSamples = 0;
static uint32_t sfxPhase = 0;
static uint32_t lfsrState = 0xACE1u;

static inline int16_t fastNoise() {
  uint32_t bit = ((lfsrState >> 0) ^ (lfsrState >> 2) ^ (lfsrState >> 3) ^ (lfsrState >> 5)) & 1u;
  lfsrState = (lfsrState >> 1) | (bit << 15);
  return (int16_t)((lfsrState & 0xFFFF) - 32768);
}

void doomAudioInit() {
  doomAudioReset();
}

void doomAudioReset() {
  seqIdx = 0;
  seqSamplesLeft = (DOOM_SAMPLE_RATE * E1M1_SEQ[0].ms) / 1000;
  phaseBass = 0;
  phaseLead = 0;
  activeSfx = SFX_NONE;
  pendingSfx = SFX_NONE;
  sfxTotalSamples = 0;
  sfxElapsedSamples = 0;
}

void doomAudioPlaySfx(DoomSfxId sfx) {
  pendingSfx = sfx;
}

void doomAudioSetMusic(bool enabled) {
  musicEnabled = enabled;
}

bool doomAudioIsMusicEnabled() {
  return musicEnabled;
}

static void startSfx(DoomSfxId sfx) {
  activeSfx = sfx;
  sfxElapsedSamples = 0;
  sfxPhase = 0;
  switch (sfx) {
    case SFX_PISTOL:        sfxTotalSamples = (DOOM_SAMPLE_RATE * 150) / 1000; break;
    case SFX_SHOTGUN:       sfxTotalSamples = (DOOM_SAMPLE_RATE * 340) / 1000; break;
    case SFX_DOOR:          sfxTotalSamples = (DOOM_SAMPLE_RATE * 260) / 1000; break;
    case SFX_EXPLOSION:     sfxTotalSamples = (DOOM_SAMPLE_RATE * 420) / 1000; break;
    case SFX_ENEMY_PAIN:    sfxTotalSamples = (DOOM_SAMPLE_RATE * 160) / 1000; break;
    case SFX_ENEMY_DIE:     sfxTotalSamples = (DOOM_SAMPLE_RATE * 300) / 1000; break;
    case SFX_PLAYER_HURT:   sfxTotalSamples = (DOOM_SAMPLE_RATE * 210) / 1000; break;
    case SFX_PICKUP:        sfxTotalSamples = (DOOM_SAMPLE_RATE * 130) / 1000; break;
    case SFX_SECRET_UNLOCK: sfxTotalSamples = (DOOM_SAMPLE_RATE * 450) / 1000; break;
    default:                sfxTotalSamples = 0; activeSfx = SFX_NONE; break;
  }
}

void doomAudioRenderBlock(I2S& i2s, int vol, int16_t maxSafeAmp) {
  const int BLOCK_SAMPLES = 256;

  if (pendingSfx != SFX_NONE) {
    DoomSfxId next = pendingSfx;
    pendingSfx = SFX_NONE;
    startSfx(next);
  }

  if (vol <= 0) {
    for (int i = 0; i < BLOCK_SAMPLES; i++) {
      i2s.write((int16_t)0);
      i2s.write((int16_t)0);
    }
    return;
  }

  int32_t masterAmp = (maxSafeAmp * vol) / 10;

  for (int i = 0; i < BLOCK_SAMPLES; i++) {
    int32_t mix = 0;

    // --- CANAL 1: Musica E1M1 (Bajo distorsionado + octava lead) ---
    if (musicEnabled) {
      if (seqSamplesLeft <= 0) {
        seqIdx = (seqIdx + 1) % E1M1_LEN;
        seqSamplesLeft = (DOOM_SAMPLE_RATE * E1M1_SEQ[seqIdx].ms) / 1000;
      }
      uint16_t f = E1M1_SEQ[seqIdx].freq;
      if (f > 0) {
        uint32_t incBass = (uint32_t)(((uint64_t)f << 32) / DOOM_SAMPLE_RATE);
        uint32_t incLead = incBass * 2;
        phaseBass += incBass;
        phaseLead += incLead;

        // Onda sierra con recorte suave estilo guitarra metal retro
        int32_t sawB = (int32_t)(phaseBass >> 17) - 16384;
        if (sawB > 9500) sawB = 9500;
        if (sawB < -9500) sawB = -9500;

        int32_t sqL = (phaseLead & 0x80000000u) ? 5500 : -5500;
        mix += (sawB + sqL) / 3;
      }
      seqSamplesLeft--;
    }

    // --- CANAL 2: Efectos de Sonido (SFX) ---
    if (activeSfx != SFX_NONE && sfxElapsedSamples < sfxTotalSamples) {
      int32_t env = 32768 - ((sfxElapsedSamples * 32768) / sfxTotalSamples);
      int32_t sfxVal = 0;

      if (activeSfx == SFX_PISTOL) {
        uint32_t freq = 520 - ((sfxElapsedSamples * 420) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t punch = (sfxPhase & 0x80000000u) ? 16000 : -16000;
        int32_t nz = fastNoise() >> 1;
        sfxVal = ((punch + nz) * env) >> 15;
      }
      else if (activeSfx == SFX_SHOTGUN) {
        int part = (sfxElapsedSamples * 100) / sfxTotalSamples;
        if (part < 55) {
          // Explosion inicial del disparo
          uint32_t freq = 240 - (part * 3);
          sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
          int32_t boom = (sfxPhase & 0x80000000u) ? 20000 : -20000;
          int32_t nz = fastNoise();
          sfxVal = ((boom + nz) * env) >> 15;
        } else if (part > 68 && part < 78) {
          // Primer golpe de corredera ("chk")
          sfxVal = fastNoise() >> 2;
        } else if (part > 84 && part < 95) {
          // Segundo golpe de corredera ("chk")
          sfxVal = fastNoise() >> 2;
        }
      }
      else if (activeSfx == SFX_DOOR) {
        uint32_t freq = 95 + ((sfxElapsedSamples * 55) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t motor = (int32_t)(sfxPhase >> 17) - 16384;
        sfxVal = ((motor + (fastNoise() >> 3)) * env) >> 16;
      }
      else if (activeSfx == SFX_EXPLOSION) {
        uint32_t freq = 110 - ((sfxElapsedSamples * 75) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t sub = (sfxPhase & 0x80000000u) ? 22000 : -22000;
        sfxVal = ((sub + fastNoise()) * env) >> 15;
      }
      else if (activeSfx == SFX_ENEMY_PAIN || activeSfx == SFX_ENEMY_DIE) {
        uint32_t startF = (activeSfx == SFX_ENEMY_PAIN) ? 340 : 260;
        uint32_t endF   = (activeSfx == SFX_ENEMY_PAIN) ? 140 : 65;
        uint32_t freq = startF - (((startF - endF) * sfxElapsedSamples) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t growl = (int32_t)(sfxPhase >> 17) - 16384;
        sfxVal = ((growl + (fastNoise() >> 2)) * env) >> 15;
      }
      else if (activeSfx == SFX_PLAYER_HURT) {
        uint32_t freq = 190 - ((sfxElapsedSamples * 90) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t grunt = (sfxPhase & 0x80000000u) ? 18000 : -18000;
        sfxVal = (grunt * env) >> 15;
      }
      else if (activeSfx == SFX_PICKUP) {
        uint32_t freq = (sfxElapsedSamples < sfxTotalSamples / 2) ? 660 : 990;
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t tone = (sfxPhase & 0x80000000u) ? 14000 : -14000;
        sfxVal = (tone * env) >> 15;
      }
      else if (activeSfx == SFX_SECRET_UNLOCK) {
        uint32_t freq = 110 - ((sfxElapsedSamples * 55) / sfxTotalSamples);
        sfxPhase += (uint32_t)(((uint64_t)freq << 32) / DOOM_SAMPLE_RATE);
        int32_t chord = (int32_t)(sfxPhase >> 17) - 16384;
        sfxVal = (chord * env) >> 15;
      }

      mix += (sfxVal * 3) / 4;
      sfxElapsedSamples++;
      if (sfxElapsedSamples >= sfxTotalSamples) {
        activeSfx = SFX_NONE;
      }
    }

    if (mix > 32767) mix = 32767;
    if (mix < -32768) mix = -32768;

    int16_t outSample = (int16_t)((mix * masterAmp) >> 15);
    i2s.write(outSample);
    i2s.write(outSample);
  }
}