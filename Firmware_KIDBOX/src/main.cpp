#include <Arduino.h>
#include <TFT_eSPI.h>
#include <I2S.h>
#include <math.h>
#include "doom/doom_audio.h"
#include "doom/doom_engine.h"

// ============================================================================
// 1. PINES DE HARDWARE (Validados en PCB definitiva)
// ============================================================================
#define TFT_BL_PIN 26

#define BTN_UP     18
#define BTN_DOWN   16
#define BTN_LEFT   17
#define BTN_RIGHT  19
#define BTN_A      15
#define BTN_B      14
#define BTN_SELECT 12
#define BTN_START  13

#define I2S_BCLK   20
#define I2S_LRCK   21
#define I2S_DOUT   22

// ============================================================================
// 2. AUDIO DUAL-CORE (NÚCLEO 1) - TOPE MAX 3% (-30 dBFS) Y DEFAULT 6/10 (-35 dBFS)
// ============================================================================
#define SAMPLE_RATE    44100
#define MAX_16BIT      32767
#define SAFE_VOL_CAP   0.030f  // ~983 / 32767 = -30.5 dBFS pico en 10/10
#define MAX_SAFE_AMP   ((int16_t)(MAX_16BIT * SAFE_VOL_CAP))

struct ToneCmd {
  uint16_t freq;       // 0 = silencio
  uint16_t durationMs;
};

#define AUDIO_QUEUE_SIZE 32
volatile ToneCmd audioQueue[AUDIO_QUEUE_SIZE];
volatile uint8_t aqHead = 0;
volatile uint8_t aqTail = 0;
volatile int volumenGlobal = 6; // Default 6/10 = -35 dBFS (~1.8% amplitud)
volatile bool doomAudioMode = false;
int savedVolumeBeforeSleep = 6;

void playToneAsync(uint16_t freq, uint16_t durationMs) {
  uint8_t nextHead = (aqHead + 1) % AUDIO_QUEUE_SIZE;
  if (nextHead == aqTail) return;
  audioQueue[aqHead].freq = freq;
  audioQueue[aqHead].durationMs = durationMs;
  __dmb();
  aqHead = nextHead;
}

void playBootJingle() {
  playToneAsync(523, 100); playToneAsync(0, 25);
  playToneAsync(659, 100); playToneAsync(0, 25);
  playToneAsync(784, 100); playToneAsync(0, 25);
  playToneAsync(1046, 220);
}

void playWinJingle() {
  playToneAsync(523, 90);  playToneAsync(0, 25);
  playToneAsync(659, 90);  playToneAsync(0, 25);
  playToneAsync(784, 90);  playToneAsync(0, 25);
  playToneAsync(1046, 220);
}

I2S i2s(OUTPUT);

void setup1() {
  i2s.setBCLK(I2S_BCLK);
  i2s.setDATA(I2S_DOUT);
  i2s.setBitsPerSample(16);
  i2s.begin(SAMPLE_RATE);
  doomAudioInit();
}

void loop1() {
  if (doomAudioMode) {
    doomAudioRenderBlock(i2s, volumenGlobal, MAX_SAFE_AMP);
    return;
  }

  if (aqTail == aqHead) {
    delay(2);
    return;
  }

  ToneCmd cmd;
  cmd.freq = audioQueue[aqTail].freq;
  cmd.durationMs = audioQueue[aqTail].durationMs;
  __dmb();
  aqTail = (aqTail + 1) % AUDIO_QUEUE_SIZE;

  int vol = volumenGlobal;
  int totalSamples = (SAMPLE_RATE * cmd.durationMs) / 1000;

  if (vol <= 0 || cmd.freq == 0) {
    for (int i = 0; i < totalSamples; i++) {
      i2s.write((int16_t)0);
      i2s.write((int16_t)0);
    }
    return;
  }

  int32_t amp = (MAX_SAFE_AMP * vol) / 10;
  int period = SAMPLE_RATE / cmd.freq;
  if (period < 4) period = 4;
  int halfPeriod = period / 2;
  int fadeSamples = SAMPLE_RATE / 150;
  if (fadeSamples > totalSamples / 4) fadeSamples = totalSamples / 4;

  for (int i = 0; i < totalSamples; i++) {
    int pos = i % period;
    int32_t sample;
    if (pos < halfPeriod) {
      sample = -amp + ((2 * amp * pos) / halfPeriod);
    } else {
      sample = amp - ((2 * amp * (pos - halfPeriod)) / halfPeriod);
    }

    if (fadeSamples > 0) {
      if (i < fadeSamples) {
        sample = (sample * i) / fadeSamples;
      } else if (i > totalSamples - fadeSamples) {
        sample = (sample * (totalSamples - i)) / fadeSamples;
      }
    }
    i2s.write((int16_t)sample);
    i2s.write((int16_t)sample);
  }
}

// ============================================================================
// 3. PANTALLA DIRECTA 320x240 SIN PARPADEO (REDIBUJADO INCREMENTAL)
// ============================================================================
class KidboxTFT : public TFT_eSPI {
public:
  void forceLandscape320x240() {
    _init_width  = 240;
    _init_height = 320;
    _width       = 320;
    _height      = 240;
    _vpX         = 0;
    _vpY         = 0;
    _vpW         = 320;
    _vpH         = 240;
  }
};

KidboxTFT tft = KidboxTFT();

uint16_t C_BLACK, C_NAVY, C_CARD, C_WHITE, C_GRAY, C_YELLOW, C_CYAN;
uint16_t C_GREEN, C_DGREEN, C_LIME, C_RED, C_DRED, C_BLUE, C_DBLUE;
uint16_t C_DYEL, C_PURPLE, C_ORANGE, C_BROWN, C_PINK;

void initColors() {
  C_BLACK  = tft.color565(12, 14, 20);
  C_NAVY   = tft.color565(18, 32, 68);
  C_CARD   = tft.color565(32, 42, 68);
  C_WHITE  = tft.color565(245, 247, 250);
  C_GRAY   = tft.color565(130, 140, 160);
  C_YELLOW = tft.color565(255, 214, 10);
  C_CYAN   = tft.color565(0, 212, 255);
  C_GREEN  = tft.color565(46, 204, 113);
  C_DGREEN = tft.color565(24, 106, 59);
  C_LIME   = tft.color565(130, 224, 65);
  C_RED    = tft.color565(231, 76, 60);
  C_DRED   = tft.color565(120, 36, 28);
  C_BLUE   = tft.color565(52, 152, 219);
  C_DBLUE  = tft.color565(26, 76, 110);
  C_DYEL   = tft.color565(130, 105, 5);
  C_PURPLE = tft.color565(155, 89, 182);
  C_ORANGE = tft.color565(243, 156, 18);
  C_BROWN  = tft.color565(110, 72, 42);
  C_PINK   = tft.color565(232, 67, 147);
}

enum ButtonId {
  B_NONE = -1,
  B_UP = 0, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_SELECT, B_START
};

const uint8_t BTN_PINS[8] = {
  BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_SELECT, BTN_START
};
bool btnLastState[8] = {true, true, true, true, true, true, true, true};
unsigned long btnLastDebounce[8] = {0};

ButtonId pollButton() {
  unsigned long now = millis();
  for (int i = 0; i < 8; i++) {
    bool reading = digitalRead(BTN_PINS[i]);
    if (reading != btnLastState[i] && (now - btnLastDebounce[i]) > 35) {
      btnLastDebounce[i] = now;
      btnLastState[i] = reading;
      if (reading == LOW) {
        return (ButtonId)i;
      }
    }
  }
  return B_NONE;
}

// ============================================================================
// 4. ESTADOS Y VARIABLES DEL SISTEMA
// ============================================================================
enum AppState {
  STATE_BOOT,
  STATE_TITLE,
  STATE_MENU,
  STATE_INSTRUCTIONS,
  STATE_GAME_SIMON,
  STATE_GAME_MEMORICE,
  STATE_GAME_WORM,
  STATE_DOOM,
  STATE_SLEEP
};

enum OverlayState {
  OV_NONE,
  OV_PAUSE,
  OV_CONTROLS,
  OV_SETTINGS,
  OV_LEVEL_SELECT,
  OV_DEV_MONITOR
};

AppState state = STATE_BOOT;
OverlayState overlay = OV_NONE;
OverlayState settingsReturn = OV_NONE;
AppState pendingGame = STATE_GAME_SIMON;

int brightness = 90; // 20..100 %
bool langEN = false; // false = ES, true = EN
bool fullRedraw = true;
bool partialRedraw = false;
bool overlayPartialRedraw = false;

int menuGameIndex = 0;    // 0..2 (Notas Musicales, Memorice, Apple Worm)
int menuRow = 0;          // 0 = Juegos (arriba), 1 = Sistema (abajo: Ajustes / Suspender)
int menuSysIndex = 0;     // 0 = Ajustes, 1 = Suspender
int menuAnimOffset = 0;   // Desplazamiento horizontal suave del carrusel
bool menuCardsDirty = false;
bool menuDockDirty = false;
bool menuFooterDirty = false;

int pauseIndex = 0;       // 0..4
int settingsIndex = 0;    // 0..2
int levelSelectCursor = 0;

// Secuencia oculta en Pantalla de Titulo para desbloquear DOOM:
// ABAJO, ABAJO, IZQUIERDA, DERECHA, B, A
const ButtonId DOOM_SECRET_CODE[6] = {B_DOWN, B_DOWN, B_LEFT, B_RIGHT, B_B, B_A};
int doomCodeStep = 0;

// Telemetría y navegación del Monitor de Sistema (Atajo SELECT + B)
unsigned long lastDevUpdateMs = 0;
unsigned long devLoopCounter = 0;
unsigned long devFpsSampleMs = 0;
int devMeasuredHz = 95;
uint8_t lastDevBtnMask = 0;
bool bootBiosTriggered = false;
bool prevBootBiosTriggered = false;
unsigned long menuDevHoldStartMs = 0;
unsigned long devBHoldStartMs = 0;
int lastDevHoldStep = -1;
int devMenuIndex = 0;          // 0 = Limite de Uso, 1 = Probar Botones GPIO
bool devBtnTestActive = false; // true al presionar A sobre Probar Botones
bool devWaitBRelease = false;  // evita doble salida al soltar B tras salir del test

// Limitador parental de tiempo de sesión (Configurable ON/OFF y 1..10 min en Monitor)
bool sessionLimitEnabled = false;
int sessionLimitMinutes = 1; // 1..10 min
unsigned long sessionLimitStartMs = 0;

unsigned long lastLoopMs = 0;
unsigned long bootStartMs = 0;
unsigned long lastSleepToggleMs = 0;
bool bootJingleSent = false;
int lastBootStep = -1;
bool lastTitleBlink = true;

void applyBrightness() {
  int pwm = map(brightness, 20, 100, 40, 255);
  analogWrite(TFT_BL_PIN, pwm);
}

void drawCentered(const char* txt, int x, int y, uint16_t color, uint8_t size);
void drawLeft(const char* txt, int x, int y, uint16_t color, uint8_t size);
void drawRight(const char* txt, int x, int y, uint16_t color, uint8_t size);

void openDevMonitor(unsigned long now) {
  overlay = OV_DEV_MONITOR;
  lastDevUpdateMs = now;
  lastDevBtnMask = 0;
  devBHoldStartMs = 0;
  lastDevHoldStep = -1;
  devMenuIndex = 0;
  devBtnTestActive = false;
  devWaitBRelease = false;
  btnLastState[B_SELECT] = digitalRead(BTN_SELECT);
  btnLastState[B_B] = digitalRead(BTN_B);
  btnLastDebounce[B_SELECT] = now;
  btnLastDebounce[B_B] = now;
  playToneAsync(1046, 55);
  playToneAsync(1318, 85);
  fullRedraw = true;
}

void enterSleepMode() {
  if (state == STATE_DOOM) {
    doomAudioMode = false;
    doomExit();
  }
  savedVolumeBeforeSleep = volumenGlobal;
  volumenGlobal = 0;
  aqTail = aqHead;

  tft.forceLandscape320x240();
  tft.fillScreen(C_BLACK);

  analogWrite(TFT_BL_PIN, 0);
  digitalWrite(TFT_BL_PIN, LOW);
  tft.writecommand(0x10); // ILI9341 Sleep In

  overlay = OV_NONE;
  state = STATE_SLEEP;
}

void triggerSessionLimitReached() {
  if (state == STATE_DOOM) {
    doomAudioMode = false;
    doomExit();
  }
  overlay = OV_NONE;
  devBtnTestActive = false;
  sessionLimitEnabled = false;
  sessionLimitStartMs = 0;

  aqTail = aqHead;
  playToneAsync(784, 110); playToneAsync(0, 25);
  playToneAsync(659, 110); playToneAsync(0, 25);
  playToneAsync(523, 120); playToneAsync(0, 30);
  playToneAsync(392, 260);

  tft.forceLandscape320x240();
  tft.fillScreen(C_NAVY);
  tft.drawRoundRect(12, 12, 296, 216, 10, C_YELLOW);
  tft.drawRoundRect(14, 14, 292, 212, 9, C_CYAN);

  const char* letters[6] = {"K", "I", "D", "B", "O", "X"};
  uint16_t cols[6] = {C_RED, C_YELLOW, C_GREEN, C_CYAN, C_ORANGE, C_PURPLE};
  for (int i = 0; i < 6; i++) {
    int bx = 85 + i * 30;
    tft.fillRoundRect(bx - 11, 30, 22, 28, 4, C_CARD);
    drawCentered(letters[i], bx, 44, cols[i], 2);
  }

  tft.fillRoundRect(26, 74, 268, 86, 8, C_CARD);
  tft.drawRoundRect(26, 74, 268, 86, 8, C_RED);
  drawCentered(langEN ? "TIME LIMIT REACHED" : "LIMITE DE TIEMPO ALCANZADO", 160, 96, C_YELLOW, 1);

  char subBuf[48];
  snprintf(subBuf, sizeof(subBuf),
           langEN ? "Session completed (%d min)" : "Tiempo de sesion cumplido (%d min)",
           sessionLimitMinutes);
  drawCentered(subBuf, 160, 118, C_WHITE, 1);
  drawCentered(langEN ? "Rest your eyes - Entering Sleep..." : "Descansa tus ojos - Suspendiendo...", 160, 140, C_CYAN, 1);

  tft.fillRoundRect(50, 178, 220, 10, 5, C_CARD);
  const int steps = 35;
  for (int s = 0; s <= steps; s++) {
    int w = (216 * s) / steps;
    if (w > 0) tft.fillRoundRect(52, 180, w, 6, 3, C_ORANGE);
    delay(100);
  }

  lastSleepToggleMs = millis();
  enterSleepMode();
}

void wakeFromSleepMode() {
  tft.writecommand(0x11); // ILI9341 Sleep Out
  delay(120);
  tft.forceLandscape320x240();
  applyBrightness();
  volumenGlobal = savedVolumeBeforeSleep;

  for (int i = 0; i < 8; i++) {
    btnLastState[i] = digitalRead(BTN_PINS[i]);
    btnLastDebounce[i] = millis();
  }

  bootStartMs = millis();
  lastLoopMs = bootStartMs;
  bootJingleSent = false;
  bootBiosTriggered = false;
  prevBootBiosTriggered = false;
  lastBootStep = -1;
  doomCodeStep = 0;
  state = STATE_BOOT;
  fullRedraw = true;
}

// ============================================================================
// 5. JUEGO 1: NOTAS MUSICALES (FACIL / MEDIO / EXPERTO + ACELERACION PROGRESIVA)
// ============================================================================
const uint16_t SIMON_FREQS[4] = {523, 659, 784, 1046};
const char* SIMON_DIRS[4]     = {"UP", "RIGHT", "DOWN", "LEFT"};
const char* SIMON_NOTES[4]    = {"DO", "MI", "SOL", "DO+"};
const int SIMON_X[4]          = {132, 196, 132, 68};
const int SIMON_Y[4]          = {54, 109, 164, 109};

uint8_t simonSeq[128];
int simonLen = 0;
int simonRound = 1;
int simonPlayerIdx = 0;
int simonPhase = 0; // 0=SHOW, 1=INPUT, 2=SUCCESS_WAIT, 3=FAIL
int simonShowIdx = 0;
int simonActivePad = -1;
int prevSimonActivePad = -1;
int prevSimonPhase = -1;
int prevSimonLen = -1;
int prevSimonPlayerIdx = -1;
unsigned long simonTimer = 0;
int simonBest[3] = {0, 0, 0};
int simonDiffIdx = 0;     // 0=Fácil (+1 nota), 1=Medio (+2 notas), 2=Experto (+3 notas)
int simonUnlockedMax = 0;

int getSimonBatchSize() {
  return simonDiffIdx + 1;
}

void getSimonStepTiming(uint16_t& showDur, uint16_t& gapDur) {
  int r = max(0, simonRound - 1);
  if (simonDiffIdx == 0) {
    showDur = (uint16_t)max(230, 380 - r * 14);
    gapDur  = (uint16_t)max(115, 190 - r * 7);
  } else if (simonDiffIdx == 1) {
    showDur = (uint16_t)max(185, 330 - r * 20);
    gapDur  = (uint16_t)max(95,  165 - r * 10);
  } else {
    showDur = (uint16_t)max(150, 285 - r * 24);
    gapDur  = (uint16_t)max(75,  140 - r * 12);
  }
}

void initSimon() {
  int batch = getSimonBatchSize();
  simonLen = 0;
  for (int i = 0; i < batch; i++) {
    simonSeq[simonLen++] = random(0, 4);
  }
  simonRound = 1;
  simonPlayerIdx = 0;
  simonPhase = 0;
  simonShowIdx = 0;
  simonActivePad = -1;
  prevSimonActivePad = -1;
  prevSimonPhase = -1;
  prevSimonLen = -1;
  prevSimonPlayerIdx = -1;
  simonTimer = millis() + 450;
  overlay = OV_NONE;
  fullRedraw = true;
}

// ============================================================================
// 6. JUEGO 2: MEMORICE ESPACIAL (3 DIFICULTADES CON DESBLOQUEO)
// ============================================================================
int memDiffIdx = 0;      // 0=Fácil (4x2), 1=Medio (4x3, 15 movs), 2=Difícil (4x4, 20 movs, 50s)
int memUnlockedMax = 0;
int memCols = 4, memRows = 2;
uint8_t memCards[16];
bool memMatched[16];
int memFlipped[2];
int memFlippedCount = 0;
int memCursorX = 0, memCursorY = 0;
int memMoves = 0;
int memMaxMoves = 0;
int memTimeLimit = 0;
unsigned long memStartMs = 0;
unsigned long memCheckTimer = 0;
int memLastSecShown = -1;
bool memWin = false;
int memLoseReason = 0; // 0=none, 1=MOVES, 2=TIME

int memDirtyCard1 = -1;
int memDirtyCard2 = -1;
bool memDirtyTopBar = false;

void initMemorice() {
  if (memDiffIdx == 0)      { memCols = 4; memRows = 2; memMaxMoves = 0;  memTimeLimit = 0;  }
  else if (memDiffIdx == 1) { memCols = 4; memRows = 3; memMaxMoves = 15; memTimeLimit = 0;  }
  else                      { memCols = 4; memRows = 4; memMaxMoves = 20; memTimeLimit = 50; }

  int total = memCols * memRows;
  int pairs = total / 2;
  for (int i = 0; i < pairs; i++) {
    memCards[i * 2] = i;
    memCards[i * 2 + 1] = i;
  }
  for (int i = total - 1; i > 0; i--) {
    int j = random(0, i + 1);
    uint8_t tmp = memCards[i];
    memCards[i] = memCards[j];
    memCards[j] = tmp;
  }
  for (int i = 0; i < 16; i++) memMatched[i] = false;

  memFlippedCount = 0;
  memCursorX = 0;
  memCursorY = 0;
  memMoves = 0;
  memStartMs = millis();
  memLastSecShown = -1;
  memWin = false;
  memLoseReason = 0;
  memDirtyCard1 = -1;
  memDirtyCard2 = -1;
  memDirtyTopBar = false;
  overlay = OV_NONE;
  fullRedraw = true;
}

// ============================================================================
// 7. JUEGO 3: APPLE WORM (15 NIVELES PROGRESIVOS + TRANSICION SIN PARPADEO)
// ============================================================================
#define WORM_LEVEL_COUNT 15

struct Pt { int8_t x, y; };

struct WormLevelDef {
  const char* nameES;
  const char* nameEN;
  int maxSteps; // -1 = libre
  uint8_t wormLen;
  Pt worm[3];
  uint8_t appleCount;
  Pt apples[3];
  Pt portal;
  uint8_t wallCount;
  Pt walls[48];
};

const WormLevelDef WORM_LEVELS[WORM_LEVEL_COUNT] = {
  {
    "Primer Bocado", "First Bite", -1,
    3, {{3,6},{2,6},{1,6}},
    2, {{6,6},{9,6},{0,0}},
    {13,5},
    18, {{1,7},{2,7},{3,7},{4,7},{5,7},{6,7},{7,7},{8,7},{9,7},{10,7},{11,7},{12,7},{13,7},{14,7},
         {11,6},{12,6},{13,6},{14,6}}
  },
  {
    "El Puente", "The Bridge", -1,
    3, {{3,6},{2,6},{1,6}},
    2, {{4,5},{11,6},{0,0}},
    {13,6},
    12, {{1,7},{2,7},{3,7},{4,7},{5,7},{8,7},{9,7},{10,7},{11,7},{12,7},{13,7},{14,7}}
  },
  {
    "Orden Critico", "Critical Order", -1,
    3, {{3,4},{2,4},{1,4}},
    2, {{6,4},{9,7},{0,0}},
    {14,3},
    29, {{1,5},{2,5},{3,5},{4,5},{6,5},
         {3,8},{4,8},{5,8},{6,8},{7,8},{8,8},{9,8},{10,8},{11,8},{12,8},{13,8},{14,8},
         {12,4},{13,4},{14,4},{12,5},{13,5},{14,5},{12,6},{13,6},{14,6},{12,7},{13,7},{14,7}}
  },
  {
    "Escalera Rota", "Broken Stairs", -1,
    3, {{3,7},{2,7},{1,7}},
    3, {{6,6},{10,5},{13,4}},
    {15,4},
    12, {{1,8},{2,8},{3,8},{5,7},{6,7},{7,7},{9,6},{10,6},{11,6},{13,5},{14,5},{15,5}}
  },
  {
    "El Pozo", "The Well", -1,
    3, {{3,2},{2,2},{1,2}},
    2, {{4,2},{7,7},{0,0}},
    {14,4},
    33, {{1,3},{2,3},{3,3},{4,3},
         {3,8},{4,8},{5,8},{6,8},{7,8},{8,8},{9,8},{10,8},{11,8},
         {10,5},{11,5},{12,5},{13,5},{14,5},{10,6},{11,6},{12,6},{13,6},{14,6},{10,7},{11,7},{12,7},{13,7},{14,7},
         {12,8},{13,8},{14,8},{15,5},{15,6}}
  },
  {
    "Doble Foso", "Twin Pits", 30,
    3, {{2,4},{1,4},{0,4}},
    3, {{4,4},{6,7},{10,7}},
    {15,2},
    32, {{0,5},{1,5},{2,5},{4,5},
         {3,8},{4,8},{5,8},{6,8},{7,8},
         {8,5},{8,6},{8,7},{8,8},
         {9,8},{10,8},{11,8},{12,8},
         {13,3},{14,3},{15,3},{13,4},{14,4},{15,4},{13,5},{14,5},{15,5},{13,6},{14,6},{15,6},{13,7},{14,7},{15,7}}
  },
  {
    "Islas Aereas", "Sky Islands", 24,
    3, {{2,4},{1,4},{0,4}},
    3, {{3,3},{6,4},{10,4}},
    {15,4},
    9, {{0,5},{1,5},{2,5},{3,5},{6,5},{10,5},{13,5},{14,5},{15,5}}
  },
  {
    "El Tunel", "The Tunnel", 32,
    3, {{2,7},{1,7},{0,7}},
    2, {{8,7},{6,4},{0,0}},
    {1,4},
    27, {{0,8},{1,8},{2,8},{3,8},{4,8},{5,8},{6,8},{7,8},{8,8},{9,8},{10,8},{11,8},{12,8},{13,8},{14,8},{15,8},
         {4,6},{5,6},{6,6},{7,6},{8,6},{9,6},{10,6},{11,6},
         {0,5},{1,5},{2,5}}
  },
  {
    "Apoyo Vital", "Vital Support", 28,
    3, {{2,5},{1,5},{0,5}},
    2, {{5,6},{10,5},{0,0}},
    {15,3},
    22, {{0,6},{1,6},{2,6},{3,6},{5,7},
         {7,6},{8,6},{9,6},{10,6},{11,6},{12,6},{13,6},{14,6},{15,6},
         {12,4},{13,4},{14,4},{15,4},{12,5},{13,5},{14,5},{15,5}}
  },
  {
    "Zig-Zag", "Zig-Zag", 48,
    3, {{2,8},{1,8},{0,8}},
    3, {{13,8},{2,5},{9,2}},
    {14,2},
    39, {{0,9},{1,9},{2,9},{3,9},{4,9},{5,9},{6,9},{7,9},{8,9},{9,9},{10,9},{11,9},{12,9},{13,9},{14,9},{15,9},
         {0,6},{1,6},{2,6},{3,6},{4,6},{5,6},{6,6},{7,6},{8,6},{9,6},{10,6},
         {4,3},{5,3},{6,3},{7,3},{8,3},{9,3},{10,3},{11,3},{12,3},{13,3},{14,3},{15,3}}
  },
  {
    "Salto de Fe", "Leap of Faith", 28,
    3, {{2,1},{1,1},{0,1}},
    3, {{6,4},{10,7},{12,6}},
    {15,2},
    30, {{0,2},{1,2},{2,2},
         {5,5},{6,5},
         {9,8},{10,8},{11,8},{12,8},{13,8},{14,8},{15,8},
         {13,3},{14,3},{15,3},{13,4},{14,4},{15,4},{13,5},{14,5},{15,5},{13,6},{14,6},{15,6},{13,7},{14,7},{15,7},
         {7,8},{8,8},{12,7}}
  },
  {
    "Dos Pozos", "Two Wells", 32,
    3, {{2,7},{1,7},{0,7}},
    3, {{2,5},{7,6},{12,6}},
    {15,1},
    33, {{0,8},{1,8},{2,8},{3,8},{4,8},{5,8},{6,8},{7,8},{8,8},{9,8},{10,8},{11,8},{12,8},{13,8},{14,8},{15,8},
         {2,6},
         {5,5},{5,6},{5,7},{6,7},{7,7},{8,7},{9,5},{9,6},{9,7},
         {11,4},{11,5},{11,6},{11,7},{12,7},{13,7},{14,4}}
  },
  {
    "Puente Aereo", "Air Bridge", 36,
    3, {{2,4},{1,4},{0,4}},
    3, {{5,5},{8,5},{14,4}},
    {15,0},
    18, {{0,5},{1,5},{2,5},
         {5,7},{6,7},{7,7},{8,7},{9,7},{10,7},
         {11,5},{12,5},{13,5},{14,5},{15,5},
         {15,1},{15,2},{15,3},{15,4}}
  },
  {
    "Columnas", "Pillars", 42,
    3, {{2,8},{1,8},{0,8}},
    3, {{1,6},{10,8},{13,4}},
    {15,2},
    35, {{0,9},{1,9},{2,9},{3,9},{4,9},{5,9},{6,9},{7,9},{8,9},{9,9},{10,9},{11,9},{12,9},{13,9},{14,9},{15,9},
         {1,7},
         {4,6},{4,7},{4,8},
         {8,2},{8,3},{8,4},{8,5},
         {12,5},{12,6},{12,7},{12,8},{13,5},
         {15,3},{15,4},{15,5},{15,6},{15,7},{15,8}}
  },
  {
    "La Torre Final", "Final Tower", 34,
    3, {{2,7},{1,7},{0,7}},
    3, {{4,7},{7,5},{11,3}},
    {15,1},
    40, {{0,8},{1,8},{2,8},{3,8},{4,8},{5,8},{6,8},{7,8},{8,8},{9,8},{10,8},{11,8},{12,8},{13,8},{14,8},{15,8},
         {6,6},{7,6},{6,7},{7,7},
         {10,4},{11,4},{10,5},{11,5},{10,6},{11,6},{10,7},{11,7},
         {14,2},{15,2},{14,3},{15,3},{14,4},{15,4},{14,5},{15,5},{14,6},{15,6},{14,7},{15,7}}
  }
};

int wormLvlIdx = 0;
int wormUnlockedMax = 0;
Pt wormBody[16];
int wormLen = 3;
Pt prevWormBody[16];
int prevWormLen = 0;
int prevWormAppleCount = 0;
bool wormStepDirty = false;
bool wormBgDrawn = false;
Pt wormApples[3];
int wormAppleCount = 0;
int wormStepsLeft = -1;
int wormStatus = 0; // 0=PLAY, 1=FALLING, 2=LEVEL_CLEAR, 3=ALL_CLEAR, 4=OUT_OF_STEPS
unsigned long wormFallTimer = 0;

void initWormLevel(int idx) {
  wormLvlIdx = idx % WORM_LEVEL_COUNT;
  const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
  wormLen = lv.wormLen;
  for (int i = 0; i < wormLen; i++) wormBody[i] = lv.worm[i];
  wormAppleCount = lv.appleCount;
  for (int i = 0; i < wormAppleCount; i++) wormApples[i] = lv.apples[i];
  wormStepsLeft = lv.maxSteps;
  wormStatus = 0;
  wormStepDirty = false;
  overlay = OV_NONE;
  fullRedraw = true;
}

bool isWormWall(int x, int y) {
  const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
  for (int i = 0; i < lv.wallCount; i++) {
    if (lv.walls[i].x == x && lv.walls[i].y == y) return true;
  }
  return false;
}

bool isWormSupported() {
  for (int i = 0; i < wormLen; i++) {
    int cx = wormBody[i].x;
    int cy = wormBody[i].y + 1;
    if (isWormWall(cx, cy)) return true;
    for (int a = 0; a < wormAppleCount; a++) {
      if (wormApples[a].x == cx && wormApples[a].y == cy) return true;
    }
  }
  return false;
}

void restartCurrentGame() {
  if (state == STATE_GAME_SIMON) initSimon();
  else if (state == STATE_GAME_MEMORICE) initMemorice();
  else if (state == STATE_GAME_WORM) initWormLevel(wormLvlIdx);
}

// ============================================================================
// 8. FUNCIONES DE DIBUJO DIRECTO SOBRE TFT (320x240 COMPLETO Y SIN PARPADEO)
// ============================================================================
void drawCentered(const char* txt, int x, int y, uint16_t color, uint8_t size) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.drawString(txt, x, y);
}

void drawLeft(const char* txt, int x, int y, uint16_t color, uint8_t size) {
  tft.setTextDatum(TL_DATUM);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.drawString(txt, x, y);
}

void drawRight(const char* txt, int x, int y, uint16_t color, uint8_t size) {
  tft.setTextDatum(TR_DATUM);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.drawString(txt, x, y);
}

void drawShapeIcon(int shapeId, int cx, int cy, int size, uint16_t col) {
  int r = size / 2;
  switch (shapeId) {
    case 0:
      tft.fillCircle(cx, cy, r, col);
      tft.drawCircle(cx, cy, r, C_WHITE);
      break;
    case 1:
      tft.fillTriangle(cx, cy - r, cx - r, cy + r, cx + r, cy + r, col);
      tft.drawTriangle(cx, cy - r, cx - r, cy + r, cx + r, cy + r, C_WHITE);
      break;
    case 2:
      tft.fillTriangle(cx, cy - r, cx + r, cy, cx - r, cy, col);
      tft.fillTriangle(cx, cy + r, cx + r, cy, cx - r, cy, col);
      tft.drawLine(cx, cy - r, cx + r, cy, C_WHITE);
      tft.drawLine(cx + r, cy, cx, cy + r, C_WHITE);
      tft.drawLine(cx, cy + r, cx - r, cy, C_WHITE);
      tft.drawLine(cx - r, cy, cx, cy - r, C_WHITE);
      break;
    case 3: {
      int t = max(4, r / 2);
      tft.fillRect(cx - t / 2, cy - r, t, r * 2, col);
      tft.fillRect(cx - r, cy - t / 2, r * 2, t, col);
      break;
    }
    case 4:
      tft.fillTriangle(cx, cy - r, cx - r + 2, cy + r / 2, cx + r - 2, cy + r / 2, col);
      tft.fillTriangle(cx, cy + r, cx - r + 2, cy - r / 2, cx + r - 2, cy - r / 2, col);
      break;
    case 5:
      tft.fillRoundRect(cx - r, cy - r, r * 2, r * 2, 3, col);
      tft.drawRect(cx - r + 3, cy - r + 3, (r - 3) * 2, (r - 3) * 2, C_WHITE);
      break;
    case 6:
      tft.fillRect(cx - r / 2, cy - r, r, r * 2, col);
      tft.fillTriangle(cx - r / 2, cy - r, cx - r, cy, cx - r / 2, cy + r, col);
      tft.fillTriangle(cx + r / 2, cy - r, cx + r, cy, cx + r / 2, cy + r, col);
      break;
    case 7:
      tft.fillTriangle(cx - r, cy - r, cx + r, cy - r, cx, cy, col);
      tft.fillTriangle(cx, cy, cx - r, cy + r, cx + r, cy + r, col);
      break;
  }
}

void drawBootSubtitle(bool biosMode) {
  tft.fillRect(40, 166, 240, 16, C_NAVY);
  if (biosMode) {
    drawCentered("[ BIOS / DEV MODE ]", 160, 174, C_YELLOW, 1);
  } else {
    drawCentered("v3.4  |  DUAL-CORE COGNITIVE OS", 160, 174, C_GRAY, 1);
  }
}

void drawBootBar(int stepPct) {
  int w = (176 * constrain(stepPct, 0, 100)) / 100;
  if (w > 0) {
    tft.fillRoundRect(72, 148, w, 6, 3, bootBiosTriggered ? C_YELLOW : C_CYAN);
  }
}

void drawBoot(int stepPct) {
  tft.fillScreen(C_NAVY);
  const char* letters[6] = {"K", "I", "D", "B", "O", "X"};
  uint16_t cols[6] = {C_RED, C_YELLOW, C_GREEN, C_CYAN, C_ORANGE, C_PURPLE};
  for (int i = 0; i < 6; i++) {
    int bx = 74 + i * 29;
    tft.fillRoundRect(bx - 12, 72, 24, 34, 4, C_CARD);
    drawCentered(letters[i], bx, 89, cols[i], 3);
  }
  tft.fillRoundRect(70, 146, 180, 10, 5, C_CARD);
  drawBootBar(stepPct);
  drawBootSubtitle(bootBiosTriggered);
}

void drawTitleBlink(bool blinkOn) {
  if (blinkOn) {
    tft.fillRoundRect(26, 144, 268, 28, 6, C_CARD);
    tft.drawRoundRect(26, 144, 268, 28, 6, C_YELLOW);
    drawCentered(langEN ? "PRESS START TO CONTINUE" : "PULSA START PARA CONTINUAR", 160, 158, C_YELLOW, 1);
  } else {
    tft.fillRect(25, 143, 270, 30, C_NAVY);
  }
}

void drawTitle(bool blinkOn) {
  tft.fillScreen(C_NAVY);
  tft.drawRoundRect(10, 10, 300, 220, 10, C_CYAN);

  const char* letters[6] = {"K", "I", "D", "B", "O", "X"};
  uint16_t cols[6] = {C_RED, C_YELLOW, C_GREEN, C_CYAN, C_ORANGE, C_PURPLE};
  for (int i = 0; i < 6; i++) {
    int bx = 76 + i * 33;
    tft.fillRoundRect(bx - 14, 52, 28, 40, 5, C_CARD);
    tft.drawRoundRect(bx - 14, 52, 28, 40, 5, cols[i]);
    drawCentered(letters[i], bx, 72, cols[i], 3);
  }

  drawCentered(langEN ? "PORTABLE COGNITIVE CONSOLE" : "CONSOLA COGNITIVA PORTATIL", 160, 110, C_CYAN, 1);
  drawTitleBlink(blinkOn);
  drawCentered(langEN ? "SELECT + START = Sleep Mode" : "SELECT + START = Suspender", 160, 204, C_GRAY, 1);
}

void drawGameCardArt(int idx, int cx, int cy) {
  if (idx == 0) {
    tft.fillRoundRect(cx - 18, cy - 30, 36, 20, 5, C_RED);
    tft.drawRoundRect(cx - 18, cy - 30, 36, 20, 5, C_WHITE);
    tft.fillRoundRect(cx + 22, cy - 10, 36, 20, 5, C_GREEN);
    tft.drawRoundRect(cx + 22, cy - 10, 36, 20, 5, C_WHITE);
    tft.fillRoundRect(cx - 18, cy + 10, 36, 20, 5, C_BLUE);
    tft.drawRoundRect(cx - 18, cy + 10, 36, 20, 5, C_WHITE);
    tft.fillRoundRect(cx - 58, cy - 10, 36, 20, 5, C_YELLOW);
    tft.drawRoundRect(cx - 58, cy - 10, 36, 20, 5, C_WHITE);

    tft.fillCircle(cx - 4, cy + 4, 4, C_CYAN);
    tft.fillRect(cx - 1, cy - 8, 3, 12, C_CYAN);
    tft.fillRect(cx - 1, cy - 8, 8, 3, C_CYAN);
    tft.drawCircle(cx - 68, cy - 20, 3, C_YELLOW);
    tft.drawCircle(cx + 68, cy + 18, 3, C_CYAN);
  }
  else if (idx == 1) {
    tft.fillRoundRect(cx - 64, cy - 22, 38, 46, 5, C_NAVY);
    tft.drawRoundRect(cx - 64, cy - 22, 38, 46, 5, C_BLUE);
    drawCentered("?", cx - 45, cy + 1, C_GRAY, 2);

    tft.fillRoundRect(cx + 26, cy - 22, 38, 46, 5, C_CARD);
    tft.drawRoundRect(cx + 26, cy - 22, 38, 46, 5, C_GREEN);
    drawShapeIcon(1, cx + 45, cy + 1, 20, C_CYAN);

    tft.fillRoundRect(cx - 21, cy - 27, 42, 54, 6, tft.color565(36, 56, 86));
    tft.drawRoundRect(cx - 21, cy - 27, 42, 54, 6, C_YELLOW);
    drawShapeIcon(4, cx, cy, 24, C_YELLOW);
  }
  else {
    int baseY = cy + 17;
    for (int b = 0; b < 7; b++) {
      int bx = cx - 72 + b * 20;
      tft.fillRoundRect(bx, baseY, 18, 13, 3, C_BROWN);
      tft.fillRect(bx, baseY, 18, 4, C_GREEN);
    }
    for (int s = 0; s < 4; s++) {
      int sx = cx - 64 + s * 16;
      int sy = baseY - 15 - (s == 3 ? 4 : 0);
      tft.fillRoundRect(sx, sy, 15, 14, 4, (s == 3) ? C_LIME : C_GREEN);
      if (s == 3) {
        tft.fillCircle(sx + 5, sy + 5, 2, C_WHITE);
        tft.fillCircle(sx + 11, sy + 5, 2, C_WHITE);
        tft.drawPixel(sx + 5, sy + 5, C_BLACK);
        tft.drawPixel(sx + 11, sy + 5, C_BLACK);
      }
    }
    tft.fillCircle(cx + 16, baseY - 9, 7, C_RED);
    tft.fillRect(cx + 15, baseY - 19, 3, 4, C_GREEN);

    tft.drawCircle(cx + 54, baseY - 11, 10, C_CYAN);
    tft.drawCircle(cx + 54, baseY - 11, 7, C_WHITE);
    tft.fillCircle(cx + 54, baseY - 11, 4, C_BLUE);
  }
}

void drawCarouselGameCard(int idx, int centerX, bool isCenter, bool rowFocused) {
  int cardW = isCenter ? 224 : 196;
  int cardH = isCenter ? 142 : 122;
  int x = centerX - cardW / 2;
  int y = isCenter ? 30 : 40;

  if (x + cardW <= 0 || x >= 320) return;

  const char* titlesES[3] = {"Notas Musicales", "Memorice", "Apple Worm"};
  const char* titlesEN[3] = {"Musical Notes", "Memory Match", "Apple Worm"};
  const char* subsES[3]   = {"Memoria auditiva y ritmo", "Memoria visual y atencion", "Logica espacial y puzles"};
  const char* subsEN[3]   = {"Auditory & rhythm memory", "Visual memory & focus", "Spatial logic & puzzles"};
  uint16_t accents[3]     = {C_CYAN, C_GREEN, C_LIME};

  uint16_t bg = isCenter ? (rowFocused ? C_CARD : tft.color565(24, 32, 52)) : tft.color565(20, 25, 38);
  uint16_t border = isCenter ? (rowFocused ? accents[idx] : C_GRAY) : tft.color565(55, 65, 85);

  tft.fillRoundRect(x, y, cardW, cardH, 10, bg);
  tft.drawRoundRect(x, y, cardW, cardH, 10, border);
  if (isCenter) {
    tft.drawRoundRect(x + 1, y + 1, cardW - 2, cardH - 2, 9, rowFocused ? border : bg);
  }

  int artH = isCenter ? 82 : 70;
  tft.fillRoundRect(x + 10, y + 8, cardW - 20, artH, 7, tft.color565(16, 22, 36));
  drawGameCardArt(idx, centerX, y + 8 + artH / 2);

  uint16_t titleCol = isCenter ? (rowFocused ? C_YELLOW : C_WHITE) : C_GRAY;
  drawCentered(langEN ? titlesEN[idx] : titlesES[idx], centerX, y + artH + 22, titleCol, isCenter ? 2 : 1);
  if (isCenter) {
    drawCentered(langEN ? subsEN[idx] : subsES[idx], centerX, y + artH + 40, rowFocused ? accents[idx] : C_GRAY, 1);
  }
}

void drawGearIcon(int cx, int cy, uint16_t col, uint16_t bgCol) {
  tft.fillCircle(cx, cy, 6, col);
  for (int a = 0; a < 8; a++) {
    float rad = a * 0.785398f;
    int gx = cx + (int)roundf(cosf(rad) * 7.5f);
    int gy = cy + (int)roundf(sinf(rad) * 7.5f);
    tft.fillRect(gx - 1, gy - 1, 3, 3, col);
  }
  tft.fillCircle(cx, cy, 2, bgCol);
}

void drawMoonIcon(int cx, int cy, uint16_t col, uint16_t bgCol) {
  tft.fillCircle(cx - 1, cy, 6, col);
  tft.fillCircle(cx + 3, cy - 2, 5, bgCol);
  tft.drawPixel(cx + 5, cy - 5, C_WHITE);
  tft.drawPixel(cx + 6, cy + 2, C_CYAN);
}

void fillBlackSpan(int x1, int x2, int y, int h) {
  int left = max(0, x1);
  int right = min(320, x2);
  if (right > left) {
    tft.fillRect(left, y, right - left, h, C_BLACK);
  }
}

void drawMenuCarouselAndDots() {
  bool gamesFocused = (menuRow == 0);
  int prevIdx = (menuGameIndex + 2) % 3;
  int nextIdx = (menuGameIndex + 1) % 3;

  int baseCenter = 160 + menuAnimOffset;
  int cx0 = baseCenter - 236;
  int cx1 = baseCenter;
  int cx2 = baseCenter + 236;

  tft.setViewport(0, 26, 320, 148, false);

  fillBlackSpan(0, cx1 - 112, 26, 14);
  fillBlackSpan(cx1 + 112, 320, 26, 14);
  fillBlackSpan(0, cx1 - 112, 162, 12);
  fillBlackSpan(cx1 + 112, 320, 162, 12);

  fillBlackSpan(0, cx0 - 98, 40, 122);
  fillBlackSpan(cx0 + 98, cx1 - 112, 40, 122);
  fillBlackSpan(cx1 + 112, cx2 - 98, 40, 122);
  fillBlackSpan(cx2 + 98, 320, 40, 122);

  drawCarouselGameCard(prevIdx, cx0, false, false);
  drawCarouselGameCard(nextIdx, cx2, false, false);
  drawCarouselGameCard(menuGameIndex, cx1, true, gamesFocused);

  if (menuAnimOffset == 0 && gamesFocused) {
    tft.fillTriangle(10, 101, 22, 91, 22, 111, C_YELLOW);
    tft.fillTriangle(310, 101, 298, 91, 298, 111, C_YELLOW);
  }

  tft.resetViewport();
  tft.forceLandscape320x240();

  for (int i = 0; i < 3; i++) {
    int dx = 144 + i * 16;
    tft.fillRect(dx - 6, 175, 12, 7, C_BLACK);
    if (i == menuGameIndex) {
      tft.fillRoundRect(dx - 5, 176, 10, 5, 2, gamesFocused ? C_YELLOW : C_GRAY);
    } else {
      tft.fillCircle(dx, 178, 2, C_GRAY);
    }
  }
}

void drawMenuDock() {
  bool sysFocused = (menuRow == 1);

  const int pillX[2] = {24, 166};
  const int pillW = 130;
  const uint16_t accentCols[2] = {C_ORANGE, C_PINK};
  const char* labelsES[2] = {"Ajustes", "Suspender"};
  const char* labelsEN[2] = {"Settings", "Sleep"};

  for (int i = 0; i < 2; i++) {
    bool sel = sysFocused && (menuSysIndex == i);
    uint16_t bg = sel ? C_CARD : tft.color565(20, 25, 38);
    uint16_t border = sel ? accentCols[i] : tft.color565(55, 65, 85);

    tft.fillRoundRect(pillX[i], 187, pillW, 33, 7, bg);
    tft.drawRoundRect(pillX[i], 187, pillW, 33, 7, border);
    if (sel) tft.drawRoundRect(pillX[i] + 1, 188, pillW - 2, 31, 6, C_YELLOW);

    int icx = pillX[i] + 22;
    int icy = 203;
    if (i == 0) drawGearIcon(icx, icy, sel ? C_ORANGE : C_GRAY, bg);
    else drawMoonIcon(icx, icy, sel ? C_YELLOW : C_GRAY, bg);

    drawLeft(langEN ? labelsEN[i] : labelsES[i], pillX[i] + 38, 200, sel ? C_YELLOW : C_WHITE, 1);
  }
}

void drawMenuFooter() {
  tft.fillRect(20, 224, 280, 14, C_BLACK);
  if (menuRow == 0) {
    drawCentered(langEN ? "<-/->: Games | v: System | A: Play" : "<-/->: Juegos | v: Sistema | A: Jugar", 160, 231, C_GRAY, 1);
  } else {
    drawCentered(langEN ? "<-/->: Option | ^: Games | A: Open" : "<-/->: Opcion | ^: Juegos | A: Entrar", 160, 231, C_GRAY, 1);
  }
}

void drawMenu() {
  tft.fillScreen(C_BLACK);

  tft.fillRect(0, 0, 320, 24, C_NAVY);
  drawLeft("KIDBOX", 10, 4, C_CYAN, 2);
  drawRight(langEN ? "SL+ST: Sleep" : "SL+ST: Suspender", 312, 8, C_GRAY, 1);
  tft.drawFastHLine(0, 24, 320, C_CYAN);

  drawMenuCarouselAndDots();
  drawMenuDock();
  drawMenuFooter();
}

void drawGameGuideCard(AppState targetGame, const char* footer) {
  tft.fillRoundRect(14, 14, 292, 212, 8, C_NAVY);
  tft.drawRoundRect(14, 14, 292, 212, 8, C_CYAN);

  const char* title = "";
  const char* l[7];

  if (targetGame == STATE_GAME_SIMON) {
    title = langEN ? "1. Musical Notes" : "1. Notas Musicales";
    if (langEN) {
      l[0]="1. Repeat the sequence of notes."; l[1]="2. Easy +1, Medium +2, Expert +3/rnd."; l[2]="3. Speed rises gently each round!"; l[3]="";
      l[4]="D-Pad: Choose color / note"; l[5]="SELECT: Difficulty list"; l[6]="START: Pause   |   SL+ST: Sleep";
    } else {
      l[0]="1. Repite la secuencia de notas."; l[1]="2. Facil +1, Medio +2, Experto +3."; l[2]="3. La velocidad sube en cada ronda."; l[3]="";
      l[4]="Cruceta: Elegir color / nota"; l[5]="SELECT: Lista dificultad"; l[6]="START: Pausa   |   SL+ST: Suspender";
    }
  } else if (targetGame == STATE_GAME_MEMORICE) {
    title = langEN ? "2. Memory Match" : "2. Memorice";
    if (langEN) {
      l[0]="1. Match all identical pairs."; l[1]="2. Beat Easy to unlock Medium/Hard."; l[2]="3. Hard adds timer + move limit."; l[3]="";
      l[4]="D-Pad: Cursor  |  A: Flip card"; l[5]="SELECT: Difficulty list"; l[6]="START: Pause   |   SL+ST: Sleep";
    } else {
      l[0]="1. Encuentra los pares iguales."; l[1]="2. Gana Facil para desbloquear."; l[2]="3. Dificil tiene tiempo y movs."; l[3]="";
      l[4]="Cruceta: Cursor  |  A: Voltear"; l[5]="SELECT: Lista dificultad"; l[6]="START: Pausa   |   SL+ST: Suspender";
    }
  } else {
    title = "3. Apple Worm";
    if (langEN) {
      l[0]="1. Eat ALL apples to open portal."; l[1]="2. Order matters! Grow to climb."; l[2]="3. Beat levels to unlock all 15."; l[3]="";
      l[4]="D-Pad: Move worm"; l[5]="SELECT: Level list (1-15)"; l[6]="START: Pause   |   SL+ST: Sleep";
    } else {
      l[0]="1. Come TODAS manzanas para abrir."; l[1]="2. El orden importa para trepar."; l[2]="3. Supera niveles (15 en total)."; l[3]="";
      l[4]="Cruceta: Mover gusano"; l[5]="SELECT: Lista niveles (1-15)"; l[6]="START: Pausa   |   SL+ST: Suspender";
    }
  }

  drawCentered(title, 160, 32, C_YELLOW, 2);
  for (int i = 0; i < 7; i++) {
    drawLeft(l[i], 26, 54 + i * 17, (i >= 4) ? C_CYAN : C_WHITE, 1);
  }
  drawCentered(footer, 160, 206, C_GREEN, 1);
}

void drawSimonPad(int i, bool lit) {
  uint16_t onCols[4]  = {C_RED, C_GREEN, C_BLUE, C_YELLOW};
  uint16_t offCols[4] = {C_DRED, C_DGREEN, C_DBLUE, C_DYEL};
  tft.fillRoundRect(SIMON_X[i], SIMON_Y[i], 56, 46, 8, lit ? onCols[i] : offCols[i]);
  tft.drawRoundRect(SIMON_X[i], SIMON_Y[i], 56, 46, 8, lit ? C_WHITE : C_GRAY);
  drawCentered(SIMON_DIRS[i], SIMON_X[i] + 28, SIMON_Y[i] + 15, C_WHITE, 1);
  drawCentered(SIMON_NOTES[i], SIMON_X[i] + 28, SIMON_Y[i] + 31, C_WHITE, 1);
}

void drawSimonDynamic(bool forceAll) {
  char buf[40];
  if (forceAll || prevSimonLen != simonLen) {
    prevSimonLen = simonLen;
    tft.fillRect(0, 0, 210, 26, C_NAVY);
    const char* diffShortES[3] = {"FAC", "MED", "EXP"};
    const char* diffShortEN[3] = {"EAS", "MED", "EXP"};
    snprintf(buf, sizeof(buf), "%s R:%d (%dN) REC:%d",
             langEN ? diffShortEN[simonDiffIdx] : diffShortES[simonDiffIdx],
             simonRound, simonLen, simonBest[simonDiffIdx]);
    drawLeft(buf, 8, 8, C_YELLOW, 1);
  }

  if (forceAll || prevSimonPhase != simonPhase || prevSimonPlayerIdx != simonPlayerIdx) {
    prevSimonPhase = simonPhase;
    prevSimonPlayerIdx = simonPlayerIdx;
    tft.fillRect(30, 30, 260, 18, C_BLACK);
    uint16_t mcol = C_CYAN;
    if (simonPhase == 0) {
      snprintf(buf, sizeof(buf), "%s", langEN ? "Watch the sequence..." : "Observa la secuencia...");
    } else if (simonPhase == 1) {
      snprintf(buf, sizeof(buf), "%s (%d/%d)", langEN ? "Your turn" : "Tu turno", simonPlayerIdx, simonLen);
      mcol = C_GREEN;
    } else if (simonPhase == 2) {
      snprintf(buf, sizeof(buf), "%s", langEN ? "Awesome! Faster next..." : "Excelente! Sube el ritmo...");
      mcol = C_YELLOW;
    } else {
      snprintf(buf, sizeof(buf), "%s", langEN ? "Oops! Press A to retry" : "Ups! Pulsa A para reintentar");
      mcol = C_RED;
    }
    drawCentered(buf, 160, 38, mcol, 1);
  }

  if (forceAll) {
    for (int i = 0; i < 4; i++) drawSimonPad(i, simonActivePad == i);
    prevSimonActivePad = simonActivePad;
  } else if (prevSimonActivePad != simonActivePad) {
    if (prevSimonActivePad >= 0) drawSimonPad(prevSimonActivePad, false);
    if (simonActivePad >= 0) drawSimonPad(simonActivePad, true);
    prevSimonActivePad = simonActivePad;
  }
}

void drawSimon() {
  tft.fillScreen(C_BLACK);
  tft.fillRect(0, 0, 320, 26, C_NAVY);
  drawRight(langEN ? "SL+ST: Sleep" : "SL+ST: Suspender", 312, 8, C_GRAY, 1);
  drawSimonDynamic(true);
  drawCentered(langEN ? "SELECT: Difficulty  |  START: Pause" : "SELECT: Dificultad  |  START: Pausa", 160, 226, C_GRAY, 1);
}

void drawMemoriceTopBar() {
  tft.fillRect(58, 4, 136, 18, C_NAVY);

  char buf[32];
  if (memMaxMoves > 0) snprintf(buf, sizeof(buf), "M:%d/%d", memMoves, memMaxMoves);
  else                 snprintf(buf, sizeof(buf), "M:%d", memMoves);
  drawLeft(buf, 62, 8, C_YELLOW, 1);

  if (memTimeLimit > 0) {
    int elapsed = (millis() - memStartMs) / 1000;
    int rem = max(0, memTimeLimit - elapsed);
    snprintf(buf, sizeof(buf), "T:%ds", rem);
    drawLeft(buf, 126, 8, rem <= 10 ? C_RED : C_GREEN, 1);
  } else {
    int matchedPairs = 0;
    for (int i = 0; i < memCols * memRows; i++) if (memMatched[i]) matchedPairs++;
    snprintf(buf, sizeof(buf), "P:%d/%d", matchedPairs / 2, (memCols * memRows) / 2);
    drawLeft(buf, 126, 8, C_GREEN, 1);
  }
}

void drawMemoriceSingleCard(int idx) {
  if (idx < 0 || idx >= memCols * memRows) return;

  uint16_t shapeCols[8] = {C_RED, C_CYAN, C_YELLOW, C_GREEN, C_PURPLE, C_ORANGE, C_PINK, C_LIME};
  int cw = 58, ch = 52, gx = 10, gy = 8;
  if (memRows == 2)      { cw = 60; ch = 74; gx = 10; gy = 14; }
  else if (memRows == 4) { cw = 58; ch = 40; gx = 8;  gy = 5;  }

  int gridW = memCols * cw + (memCols - 1) * gx;
  int gridH = memRows * ch + (memRows - 1) * gy;
  int sx = (320 - gridW) / 2;
  int sy = 28 + (192 - gridH) / 2;

  int r = idx / memCols;
  int c = idx % memCols;
  int x = sx + c * (cw + gx);
  int y = sy + r * (ch + gy);

  bool rev = memMatched[idx] || (memFlippedCount > 0 && memFlipped[0] == idx) || (memFlippedCount > 1 && memFlipped[1] == idx);
  if (rev) {
    tft.fillRoundRect(x, y, cw, ch, 5, memMatched[idx] ? tft.color565(30, 55, 45) : C_CARD);
    tft.drawRoundRect(x, y, cw, ch, 5, memMatched[idx] ? C_GREEN : C_CYAN);
    drawShapeIcon(memCards[idx], x + cw / 2, y + ch / 2, (memRows == 4) ? 20 : 26, shapeCols[memCards[idx]]);
  } else {
    tft.fillRoundRect(x, y, cw, ch, 5, C_NAVY);
    tft.drawRoundRect(x, y, cw, ch, 5, C_BLUE);
    drawCentered("?", x + cw / 2, y + ch / 2, C_GRAY, 2);
  }

  bool isCur = (c == memCursorX && r == memCursorY && !memWin && memLoseReason == 0);
  tft.drawRoundRect(x - 2, y - 2, cw + 4, ch + 4, 6, isCur ? C_YELLOW : C_BLACK);
}

void drawMemorice() {
  tft.fillScreen(C_BLACK);
  tft.fillRect(0, 0, 320, 26, C_NAVY);

  const char* diffES[3] = {"FACIL", "MEDIO", "DIFICIL"};
  const char* diffEN[3] = {"EASY", "MEDIUM", "HARD"};
  drawLeft(langEN ? diffEN[memDiffIdx] : diffES[memDiffIdx], 8, 8, C_CYAN, 1);
  drawRight(langEN ? "SL+ST: Sleep" : "SL+ST: Suspender", 312, 8, C_GRAY, 1);
  drawMemoriceTopBar();

  for (int i = 0; i < memCols * memRows; i++) {
    drawMemoriceSingleCard(i);
  }

  if (memWin || memLoseReason > 0) {
    tft.fillRoundRect(35, 86, 250, 68, 8, tft.color565(15, 25, 40));
    uint16_t bc = memWin ? C_YELLOW : C_RED;
    tft.drawRoundRect(35, 86, 250, 68, 8, bc);
    const char* msg = memWin ? (langEN ? "BOARD CLEARED!" : "TABLERO COMPLETADO!")
                             : (memLoseReason == 1 ? (langEN ? "OUT OF MOVES!" : "SIN MOVIMIENTOS!")
                                                   : (langEN ? "TIME'S UP!" : "TIEMPO AGOTADO!"));
    drawCentered(msg, 160, 108, bc, 2);
    drawCentered(langEN ? "Press A to continue" : "Pulsa A para continuar", 160, 134, C_WHITE, 1);
  }
  drawCentered(langEN ? "SELECT: Difficulty  |  START: Pause" : "SELECT: Dificultad  |  START: Pausa", 160, 226, C_GRAY, 1);
}

void drawWormTopCounter() {
  tft.fillRect(126, 4, 96, 18, C_NAVY);
  char buf[32];
  if (wormStepsLeft >= 0) {
    snprintf(buf, sizeof(buf), "M:%d P:%d", wormAppleCount, wormStepsLeft);
    drawLeft(buf, 130, 8, wormStepsLeft <= 5 ? C_RED : C_ORANGE, 1);
  } else {
    snprintf(buf, sizeof(buf), "MANZ:%d", wormAppleCount);
    drawLeft(buf, 134, 8, wormAppleCount == 0 ? C_CYAN : C_LIME, 1);
  }
}

void drawWormCell(int c, int r) {
  if (c < 0 || c >= 16 || r < 0 || r >= 10) return;

  const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
  int cell = 18, ox = 16, oy = 32;
  int x = ox + c * cell;
  int y = oy + r * cell;

  tft.fillRect(x, y, cell, cell, tft.color565(18, 22, 32));
  tft.drawFastVLine(x, y, cell, tft.color565(26, 32, 46));
  tft.drawFastHLine(x, y, cell, tft.color565(26, 32, 46));
  if (c == 15) tft.drawFastVLine(x + cell, y, cell, tft.color565(26, 32, 46));
  if (r == 9)  tft.drawFastHLine(x, y + cell, cell, tft.color565(26, 32, 46));

  if (isWormWall(c, r)) {
    tft.fillRoundRect(x + 1, y + 1, cell - 2, cell - 2, 3, C_BROWN);
    if (!isWormWall(c, r - 1)) {
      tft.fillRect(x + 1, y + 1, cell - 2, 4, C_GREEN);
    }
    return;
  }

  if (c == lv.portal.x && r == lv.portal.y) {
    int pcx = x + cell / 2;
    int pcy = y + cell / 2;
    if (wormAppleCount == 0) {
      tft.drawCircle(pcx, pcy, 7, C_CYAN);
      tft.drawCircle(pcx, pcy, 5, C_WHITE);
      tft.fillCircle(pcx, pcy, 3, C_BLUE);
    } else {
      tft.drawCircle(pcx, pcy, 6, C_GRAY);
      tft.drawLine(pcx - 3, pcy - 3, pcx + 3, pcy + 3, C_RED);
      tft.drawLine(pcx + 3, pcy - 3, pcx - 3, pcy + 3, C_RED);
    }
  }

  for (int i = 0; i < wormAppleCount; i++) {
    if (wormApples[i].x == c && wormApples[i].y == r) {
      int acx = x + cell / 2;
      int acy = y + cell / 2;
      tft.fillCircle(acx, acy + 1, 6, C_RED);
      tft.fillRect(acx - 1, acy - 7, 3, 4, C_GREEN);
    }
  }

  for (int i = 0; i < wormLen; i++) {
    if (wormBody[i].x == c && wormBody[i].y == r) {
      int sx = x + 2;
      int sy = y + 2;
      tft.fillRoundRect(sx, sy, cell - 4, cell - 4, 4, (i == 0) ? C_LIME : C_GREEN);
      if (i == 0) {
        tft.fillCircle(sx + 4, sy + 5, 2, C_WHITE);
        tft.fillCircle(sx + 10, sy + 5, 2, C_WHITE);
        tft.drawPixel(sx + 4, sy + 5, C_BLACK);
        tft.drawPixel(sx + 10, sy + 5, C_BLACK);
      }
      break;
    }
  }
}

void drawWormStep() {
  drawWormTopCounter();

  for (int i = 0; i < prevWormLen; i++) {
    drawWormCell(prevWormBody[i].x, prevWormBody[i].y);
  }
  for (int i = 0; i < wormLen; i++) {
    drawWormCell(wormBody[i].x, wormBody[i].y);
  }
  if (prevWormAppleCount > 0 && wormAppleCount == 0) {
    const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
    drawWormCell(lv.portal.x, lv.portal.y);
  }
}

void drawWorm() {
  if (!wormBgDrawn) {
    tft.fillScreen(C_BLACK);
    tft.fillRect(0, 0, 320, 26, C_NAVY);
    drawRight(langEN ? "SL+ST: Sleep" : "SL+ST: Suspender", 312, 8, C_GRAY, 1);
    drawCentered(langEN ? "SELECT: Levels (1-15) | START: Pause" : "SELECT: Niveles (1-15) | START: Pausa", 160, 226, C_GRAY, 1);
    wormBgDrawn = true;
  } else {
    tft.fillRect(0, 0, 125, 26, C_NAVY);
  }

  const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
  char buf[44];
  snprintf(buf, sizeof(buf), "N%d:%s", wormLvlIdx + 1, langEN ? lv.nameEN : lv.nameES);
  drawLeft(buf, 6, 8, C_YELLOW, 1);
  drawWormTopCounter();

  for (int r = 0; r < 10; r++) {
    for (int c = 0; c < 16; c++) {
      drawWormCell(c, r);
    }
  }

  if (wormStatus >= 2) {
    tft.fillRoundRect(35, 86, 250, 68, 8, tft.color565(15, 25, 40));
    uint16_t bc = (wormStatus == 4) ? C_RED : C_YELLOW;
    tft.drawRoundRect(35, 86, 250, 68, 8, bc);
    const char* msg = (wormStatus == 3) ? (langEN ? "ALL 15 CLEARED!" : "15 NIVELES LISTOS!")
                    : (wormStatus == 2) ? (langEN ? "LEVEL CLEARED!" : "NIVEL COMPLETADO!")
                                        : (langEN ? "OUT OF STEPS!" : "SIN ENERGIA!");
    drawCentered(msg, 160, 108, bc, 2);
    drawCentered(langEN ? "Press A to continue" : "Pulsa A para continuar", 160, 134, C_WHITE, 1);
  }
}

void drawLevelSelectList() {
  int itemCount = 3;
  int unlockedMax = 0;
  tft.fillRect(36, 30, 248, 18, C_NAVY);

  if (state == STATE_GAME_SIMON) {
    itemCount = 3;
    unlockedMax = simonUnlockedMax;
    drawCentered(langEN ? "SELECT DIFFICULTY" : "SELECCIONAR DIFICULTAD", 160, 40, C_YELLOW, 1);
  } else if (state == STATE_GAME_MEMORICE) {
    itemCount = 3;
    unlockedMax = memUnlockedMax;
    drawCentered(langEN ? "SELECT DIFFICULTY" : "SELECCIONAR DIFICULTAD", 160, 40, C_YELLOW, 1);
  } else {
    itemCount = WORM_LEVEL_COUNT;
    unlockedMax = wormUnlockedMax;
    char hdr[36];
    snprintf(hdr, sizeof(hdr), "%s (%d/%d)", langEN ? "SELECT LEVEL" : "SELECCIONAR NIVEL",
             levelSelectCursor + 1, WORM_LEVEL_COUNT);
    drawCentered(hdr, 160, 40, C_YELLOW, 1);
  }

  int visibleCount = min(6, itemCount);
  int startIdx = 0;
  if (itemCount > 6) {
    startIdx = constrain(levelSelectCursor - 2, 0, itemCount - visibleCount);
  }

  for (int row = 0; row < visibleCount; row++) {
    int i = startIdx + row;
    int rowH = (itemCount > 3) ? 22 : 36;
    int y = 55 + row * (rowH + 2);
    bool sel = (levelSelectCursor == i);
    bool unlocked = (i <= unlockedMax);

    tft.fillRect(39, y - 1, 242, rowH + 2, C_NAVY);
    tft.fillRoundRect(40, y, 240, rowH, 4, sel ? C_CARD : tft.color565(20, 28, 52));
    tft.drawRoundRect(40, y, 240, rowH, 4, sel ? (unlocked ? C_YELLOW : C_RED) : tft.color565(45, 55, 75));

    char label[48];
    if (state == STATE_GAME_SIMON) {
      const char* sES[3] = {"1. Facil (+1 nota/ronda)", "2. Medio (+2 notas/ronda)", "3. Experto (+3 notas/ronda)"};
      const char* sEN[3] = {"1. Easy (+1 note/round)", "2. Medium (+2 notes/round)", "3. Expert (+3 notes/round)"};
      snprintf(label, sizeof(label), "%s%s", sel ? "> " : "  ", langEN ? sEN[i] : sES[i]);
    } else if (state == STATE_GAME_MEMORICE) {
      const char* dES[3] = {"1. Facil (4x2 Libre)", "2. Medio (4x3 15 Movs)", "3. Dificil (4x4 Tiempo)"};
      const char* dEN[3] = {"1. Easy (4x2 Free)", "2. Medium (4x3 15 Moves)", "3. Hard (4x4 Timed)"};
      snprintf(label, sizeof(label), "%s%s", sel ? "> " : "  ", langEN ? dEN[i] : dES[i]);
    } else {
      const WormLevelDef& lv = WORM_LEVELS[i];
      snprintf(label, sizeof(label), "%s%d. %s", sel ? "> " : "  ", i + 1, langEN ? lv.nameEN : lv.nameES);
    }

    int textY = y + (rowH - 8) / 2;
    drawLeft(label, 48, textY, unlocked ? (sel ? C_YELLOW : C_WHITE) : C_GRAY, 1);

    if (!unlocked) {
      drawLeft(langEN ? "[LOCKED]" : "[BLOQ]", 224, textY, C_RED, 1);
    } else if (i < unlockedMax) {
      drawLeft("OK", 254, textY, C_GREEN, 1);
    }
  }

  tft.fillRect(280, 54, 11, 142, C_NAVY);
  if (startIdx > 0) {
    tft.fillTriangle(285, 56, 281, 62, 289, 62, C_CYAN);
  }
  if (startIdx + visibleCount < itemCount) {
    tft.fillTriangle(285, 194, 281, 188, 289, 188, C_CYAN);
  }
}

void drawLevelSelectOverlay() {
  tft.fillRoundRect(26, 22, 268, 196, 8, C_NAVY);
  tft.drawRoundRect(26, 22, 268, 196, 8, C_CYAN);
  drawLevelSelectList();
  drawCentered(langEN ? "[A] Select   [B] Cancel" : "[A] Elegir   [B] Cancelar", 160, 206, C_GRAY, 1);
}

void drawPauseItems() {
  const char* optsES[5] = {"Continuar", "Reiniciar Nivel", "Controles", "Ajustes", "Salir al Menu"};
  const char* optsEN[5] = {"Resume", "Restart Level", "Controls", "Settings", "Exit to Menu"};

  for (int i = 0; i < 5; i++) {
    int y = 66 + i * 28;
    bool sel = (pauseIndex == i);
    tft.fillRect(59, y - 4, 202, 25, C_NAVY);
    if (sel) {
      tft.fillRoundRect(60, y - 3, 200, 23, 5, C_CARD);
      tft.drawRoundRect(60, y - 3, 200, 23, 5, C_CYAN);
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "%s%s", sel ? "> " : "  ", langEN ? optsEN[i] : optsES[i]);
    drawLeft(buf, 68, y + 1, sel ? C_YELLOW : C_WHITE, 2);
  }
}

void drawPauseOverlay() {
  tft.fillRoundRect(46, 24, 228, 192, 8, C_NAVY);
  tft.drawRoundRect(46, 24, 228, 192, 8, C_YELLOW);
  drawCentered(langEN ? "PAUSED" : "PAUSA", 160, 44, C_YELLOW, 2);
  drawPauseItems();
}

void drawSettingsBody() {
  char buf[32];
  int y0 = 64;
  tft.fillRect(35, y0 - 1, 250, 38, C_NAVY);
  tft.fillRoundRect(36, y0, 248, 36, 5, (settingsIndex == 0) ? C_CARD : tft.color565(20, 28, 52));
  if (settingsIndex == 0) tft.drawRoundRect(36, y0, 248, 36, 5, C_YELLOW);
  snprintf(buf, sizeof(buf), "%s%s", (settingsIndex == 0) ? "> " : "  ", langEN ? "Volume:" : "Volumen:");
  drawLeft(buf, 44, y0 + 5, (settingsIndex == 0) ? C_YELLOW : C_WHITE, 1);

  if (volumenGlobal == 0) {
    snprintf(buf, sizeof(buf), "0/10 (MUTE)");
  } else {
    int dbfs = (int)roundf(20.0f * log10f((SAFE_VOL_CAP * volumenGlobal) / 10.0f));
    snprintf(buf, sizeof(buf), "%d/10 (%ddBFS)", volumenGlobal, dbfs);
  }
  drawLeft(buf, 174, y0 + 5, volumenGlobal > 0 ? C_GREEN : C_RED, 1);
  for (int b = 0; b < 10; b++) {
    tft.fillRoundRect(48 + b * 22, y0 + 21, 18, 8, 2, (b < volumenGlobal) ? C_GREEN : tft.color565(45, 55, 75));
  }

  int y1 = 106;
  tft.fillRect(35, y1 - 1, 250, 38, C_NAVY);
  tft.fillRoundRect(36, y1, 248, 36, 5, (settingsIndex == 1) ? C_CARD : tft.color565(20, 28, 52));
  if (settingsIndex == 1) tft.drawRoundRect(36, y1, 248, 36, 5, C_YELLOW);
  snprintf(buf, sizeof(buf), "%s%s", (settingsIndex == 1) ? "> " : "  ", langEN ? "Brightness:" : "Brillo:");
  drawLeft(buf, 44, y1 + 5, (settingsIndex == 1) ? C_YELLOW : C_WHITE, 1);
  snprintf(buf, sizeof(buf), "%d%%", brightness);
  drawLeft(buf, 240, y1 + 5, C_CYAN, 1);
  for (int b = 0; b < 10; b++) {
    tft.fillRoundRect(48 + b * 22, y1 + 21, 18, 8, 2, (b < brightness / 10) ? C_CYAN : tft.color565(45, 55, 75));
  }

  int y2 = 148;
  tft.fillRect(35, y2 - 1, 250, 30, C_NAVY);
  tft.fillRoundRect(36, y2, 248, 28, 5, (settingsIndex == 2) ? C_CARD : tft.color565(20, 28, 52));
  if (settingsIndex == 2) tft.drawRoundRect(36, y2, 248, 28, 5, C_YELLOW);
  snprintf(buf, sizeof(buf), "%s%s", (settingsIndex == 2) ? "> " : "  ", langEN ? "Language:" : "Idioma:");
  drawLeft(buf, 44, y2 + 9, (settingsIndex == 2) ? C_YELLOW : C_WHITE, 1);
  drawLeft(langEN ? "< English >" : "< Espanol >", 195, y2 + 9, C_ORANGE, 1);

  tft.fillRect(40, 188, 240, 16, C_NAVY);
  drawCentered(langEN ? "<- / ->: Adjust   B: Back" : "<- / ->: Ajustar   B: Volver", 160, 196, C_GRAY, 1);
}

void drawSettingsOverlay() {
  tft.fillRoundRect(24, 24, 272, 192, 8, C_NAVY);
  tft.drawRoundRect(24, 24, 272, 192, 8, C_CYAN);
  drawCentered(langEN ? "SYSTEM SETTINGS" : "AJUSTES DEL SISTEMA", 160, 42, C_YELLOW, 2);
  drawSettingsBody();
}

// --- Monitor de Hardware, Limitador Parental y Prueba Navegable de Botones ---
void drawDevMonitorDynamic() {
  char buf[48];
  unsigned long now = millis();

  bool pulse = ((now / 400) % 2) == 0;
  tft.fillCircle(292, 25, 4, pulse ? C_GREEN : C_DGREEN);

  // 1. MCU & TERMICA (y=36..90)
  float tempC = analogReadTemp();
  if (isnan(tempC)) tempC = 0.0f;
  uint16_t tCol = (tempC < 55.0f) ? C_GREEN : ((tempC < 70.0f) ? C_YELLOW : C_RED);
  const char* tTag = (tempC < 55.0f) ? "OK" : ((tempC < 70.0f) ? (langEN ? "WARM" : "TIBIO") : (langEN ? "HOT" : "ALTO"));

  tft.fillRect(25, 50, 128, 37, C_CARD);
  snprintf(buf, sizeof(buf), "%.1f C", tempC);
  drawLeft(buf, 28, 51, tCol, 1);
  drawRight(tTag, 150, 51, tCol, 1);

  int tBarW = constrain((int)map((long)(tempC * 10), 150, 800, 6, 120), 6, 120);
  tft.fillRoundRect(28, 63, 120, 6, 2, tft.color565(20, 28, 46));
  tft.fillRoundRect(28, 63, tBarW, 6, 2, tCol);

  uint32_t mhz = (uint32_t)(F_CPU / 1000000UL);
  unsigned long upSec = now / 1000UL;
  snprintf(buf, sizeof(buf), "%luMHz %02lu:%02lu:%02lu", mhz, upSec / 3600UL, (upSec / 60UL) % 60UL, upSec % 60UL);
  drawLeft(buf, 28, 75, C_GRAY, 1);

  // 2. MEMORIA & TFT (y=36..90)
  uint32_t freeB  = rp2040.getFreeHeap();
  uint32_t totalB = rp2040.getTotalHeap();
  uint32_t usedB  = (totalB > freeB) ? (totalB - freeB) : 0;
  int usedKB  = (int)(usedB / 1024UL);
  int totalKB = max(1, (int)(totalB / 1024UL));
  int freePct = (int)((freeB * 100UL) / max((uint32_t)1, totalB));

  tft.fillRect(167, 50, 128, 37, C_CARD);
  snprintf(buf, sizeof(buf), "RAM:%d/%dKB(%d%%)", usedKB, totalKB, 100 - freePct);
  drawLeft(buf, 170, 51, C_WHITE, 1);

  int rBarW = constrain((120 * (100 - freePct)) / 100, 4, 120);
  tft.fillRoundRect(170, 63, 120, 6, 2, tft.color565(20, 28, 46));
  tft.fillRoundRect(170, 63, rBarW, 6, 2, (freePct > 30) ? C_CYAN : C_ORANGE);

  snprintf(buf, sizeof(buf), "%s:%d%% FPS:%d", langEN ? "BL" : "Luz", brightness, devMeasuredHz);
  drawLeft(buf, 170, 75, C_YELLOW, 1);

  // 3. NUCLEOS & I2S AUDIO (y=94..128)
  uint8_t h = aqHead;
  uint8_t t = aqTail;
  uint8_t qUsed = (h >= t) ? (h - t) : (AUDIO_QUEUE_SIZE - t + h);
  bool audioBusy = (qUsed > 0);

  tft.fillRect(25, 107, 270, 19, C_CARD);
  drawLeft("C0: UI/SPI OK", 28, 107, C_GREEN, 1);
  drawLeft("C1 I2S:", 154, 107, C_WHITE, 1);
  if (volumenGlobal == 0) {
    drawLeft("MUTE", 200, 107, C_RED, 1);
  } else if (audioBusy) {
    drawLeft(langEN ? "PLAYING" : "SONANDO", 200, 107, C_YELLOW, 1);
  } else {
    drawLeft(langEN ? "READY" : "LISTO", 200, 107, C_CYAN, 1);
  }

  if (volumenGlobal == 0) {
    snprintf(buf, sizeof(buf), "Vol: 0/10 (MUTE)     %s: %d/%d", langEN ? "Queue" : "Cola", qUsed, AUDIO_QUEUE_SIZE);
  } else {
    int dbfs = (int)roundf(20.0f * log10f((SAFE_VOL_CAP * volumenGlobal) / 10.0f));
    snprintf(buf, sizeof(buf), "Vol: %d/10 (%ddBFS)   %s: %d/%d", volumenGlobal, dbfs, langEN ? "Queue" : "Cola", qUsed, AUDIO_QUEUE_SIZE);
  }
  drawLeft(buf, 28, 117, C_GRAY, 1);

  // 4. OPCION 0: LIMITADOR PARENTAL DE TIEMPO (y=132..168)
  bool limitFocused = (!devBtnTestActive && devMenuIndex == 0);
  uint16_t limitBorder = limitFocused ? C_YELLOW : (sessionLimitEnabled ? C_GREEN : C_BLUE);
  tft.drawRoundRect(22, 132, 276, 36, 5, limitBorder);
  tft.fillRect(25, 135, 270, 30, C_CARD);

  snprintf(buf, sizeof(buf), "%s%s", limitFocused ? "> " : "  ", langEN ? "TIME LIMIT:" : "LIMITE USO:");
  drawLeft(buf, 28, 137, limitFocused ? C_YELLOW : C_CYAN, 1);

  tft.fillRoundRect(114, 135, 34, 12, 3, sessionLimitEnabled ? C_DGREEN : C_DRED);
  drawCentered(sessionLimitEnabled ? "ON" : "OFF", 131, 141, sessionLimitEnabled ? C_LIME : C_WHITE, 1);

  snprintf(buf, sizeof(buf), "< %d min >", sessionLimitMinutes);
  drawRight(buf, 290, 137, limitFocused ? C_YELLOW : C_WHITE, 1);

  if (sessionLimitEnabled) {
    unsigned long totalMs = (unsigned long)sessionLimitMinutes * 60000UL;
    unsigned long elapsedMs = now - sessionLimitStartMs;
    unsigned long remSec = (elapsedMs < totalMs) ? ((totalMs - elapsedMs) / 1000UL) : 0UL;
    snprintf(buf, sizeof(buf),
             langEN ? "Left: %02lu:%02lu  |  [A] Turn OFF" : "Resta: %02lu:%02lu | [A] Apagar",
             remSec / 60UL, remSec % 60UL);
    drawLeft(buf, 28, 152, C_GREEN, 1);
  } else if (limitFocused) {
    drawLeft(langEN ? "<-/->: 1-10m | [A]: Start Timer" : "<-/->: 1-10m | [A]: Activar", 28, 152, C_WHITE, 1);
  } else {
    drawLeft(langEN ? "Status: OFF" : "Estado: Apagado (OFF)", 28, 152, C_GRAY, 1);
  }

  // 5. OPCION 1: PROBAR BOTONES EN VIVO GPIO (y=172..206)
  bool gpioFocused = (!devBtnTestActive && devMenuIndex == 1);
  uint16_t gpioBorder = devBtnTestActive ? C_GREEN : (gpioFocused ? C_YELLOW : C_BLUE);
  tft.drawRoundRect(22, 172, 276, 34, 5, gpioBorder);
  tft.fillRect(25, 174, 270, 30, C_CARD);

  if (devBtnTestActive) {
    drawLeft(langEN ? "LIVE GPIO TEST [ACTIVE]" : "BOTONES EN VIVO [ACTIVO]", 28, 175, C_LIME, 1);
  } else if (gpioFocused) {
    drawLeft(langEN ? "> TEST BUTTONS [Press A]" : "> PROBAR BOTONES [Pulsa A]", 28, 175, C_YELLOW, 1);
  } else {
    drawLeft(langEN ? "  TEST BUTTONS (GPIO)" : "  PROBAR BOTONES (GPIO)", 28, 175, C_CYAN, 1);
  }

  const char* btnNames[8] = {"UP", "DN", "LT", "RT", "A", "B", "SL", "ST"};
  for (int i = 0; i < 8; i++) {
    bool pressed = devBtnTestActive && (digitalRead(BTN_PINS[i]) == LOW);
    int bx = 28 + i * 33;
    int by = 186;
    tft.fillRoundRect(bx, by, 30, 16, 3, pressed ? C_YELLOW : tft.color565(20, 28, 46));
    tft.drawRoundRect(bx, by, 30, 16, 3, pressed ? C_WHITE : (devBtnTestActive ? C_CYAN : C_GRAY));
    drawCentered(btnNames[i], bx + 15, by + 8, pressed ? C_BLACK : (devBtnTestActive ? C_WHITE : C_GRAY), 1);
  }

  // 6. BARRA INFERIOR SALIDA (y=209..222)
  tft.fillRect(24, 209, 272, 13, C_NAVY);
  if (devBHoldStartMs > 0) {
    drawLeft(devBtnTestActive ? (langEN ? "Exit test [B]:" : "Salir test [B]:")
                              : (langEN ? "Hold [B] to exit:" : "Manteniendo [B]:"),
             28, 211, C_YELLOW, 1);
    tft.fillRoundRect(142, 211, 148, 8, 3, tft.color565(20, 28, 46));
    int fillW = constrain((int)(((now - devBHoldStartMs) * 148) / 1200), 4, 148);
    tft.fillRoundRect(142, 211, fillW, 8, 3, C_YELLOW);
  } else if (devBtnTestActive) {
    drawCentered(langEN ? "Press any key | Hold [B] 1.2s exit test" : "Prueba teclas | Manten [B] 1.2s salir", 160, 215, C_LIME, 1);
  } else {
    drawCentered(langEN ? "^/v: Select | A: Action | [B] 1.2s Exit" : "^/v: Elegir | A: Accion | [B] 1.2s Salir", 160, 215, C_GRAY, 1);
  }
}

void drawDevMonitorOverlay() {
  tft.fillRoundRect(14, 14, 292, 212, 8, C_NAVY);
  tft.drawRoundRect(14, 14, 292, 212, 8, C_CYAN);
  drawCentered(langEN ? "SYSTEM MONITOR" : "MONITOR DE SISTEMA", 154, 25, C_YELLOW, 1);

  tft.fillRoundRect(22, 36, 134, 54, 5, C_CARD);
  tft.drawRoundRect(22, 36, 134, 54, 5, C_BLUE);
  drawLeft(langEN ? "MCU & THERMAL" : "MCU & TERMICA", 28, 39, C_CYAN, 1);

  tft.fillRoundRect(164, 36, 134, 54, 5, C_CARD);
  tft.drawRoundRect(164, 36, 134, 54, 5, C_BLUE);
  drawLeft(langEN ? "MEMORY & TFT" : "MEMORIA & TFT", 170, 39, C_CYAN, 1);

  tft.fillRoundRect(22, 94, 276, 34, 5, C_CARD);
  tft.drawRoundRect(22, 94, 276, 34, 5, C_BLUE);
  drawLeft(langEN ? "DUAL-CORE & I2S AUDIO (44.1kHz)" : "NUCLEOS & AUDIO I2S (44.1kHz)", 28, 97, C_CYAN, 1);

  tft.fillRoundRect(22, 132, 276, 36, 5, C_CARD);
  tft.fillRoundRect(22, 172, 276, 34, 5, C_CARD);

  drawDevMonitorDynamic();
}

// ============================================================================
// 9. LÓGICA DE ENTRADA Y ACTUALIZACIÓN (NÚCLEO 0)
// ============================================================================
void handleInput(ButtonId btn) {
  if (btn == B_NONE || state == STATE_BOOT || state == STATE_SLEEP || state == STATE_DOOM) return;

  if (overlay == OV_DEV_MONITOR) {
    unsigned long now = millis();

    // Si está activo el Modo Prueba de Botones, ninguna tecla mueve el menú ni cambia el límite
    if (devBtnTestActive) {
      playToneAsync(440 + (int)btn * 65, 30);
      overlayPartialRedraw = true;
      return;
    }

    if (btn == B_UP || btn == B_DOWN) {
      devMenuIndex = 1 - devMenuIndex;
      playToneAsync(600, 30);
    } else if (devMenuIndex == 0) {
      // Opción 0: Limitador parental de tiempo
      if (btn == B_LEFT) {
        if (sessionLimitMinutes > 1) sessionLimitMinutes--;
        else sessionLimitMinutes = 10;
        if (sessionLimitEnabled) sessionLimitStartMs = now;
        playToneAsync(620, 30);
      } else if (btn == B_RIGHT) {
        if (sessionLimitMinutes < 10) sessionLimitMinutes++;
        else sessionLimitMinutes = 1;
        if (sessionLimitEnabled) sessionLimitStartMs = now;
        playToneAsync(740, 30);
      } else if (btn == B_A) {
        sessionLimitEnabled = !sessionLimitEnabled;
        if (sessionLimitEnabled) {
          sessionLimitStartMs = now;
          playToneAsync(880, 45);
          playToneAsync(1175, 70);
        } else {
          sessionLimitStartMs = 0;
          playToneAsync(440, 60);
        }
      }
    } else if (devMenuIndex == 1) {
      // Opción 1: Entrar al Modo Prueba de Botones en Vivo
      if (btn == B_A) {
        devBtnTestActive = true;
        devBHoldStartMs = 0;
        lastDevHoldStep = -1;
        devWaitBRelease = false;
        playToneAsync(980, 45);
        playToneAsync(1318, 65);
      }
    }

    overlayPartialRedraw = true;
    return;
  }

  if (overlay == OV_LEVEL_SELECT) {
    int maxItems = (state == STATE_GAME_WORM) ? WORM_LEVEL_COUNT : 3;
    int unlockedMax = (state == STATE_GAME_SIMON) ? simonUnlockedMax
                    : (state == STATE_GAME_MEMORICE) ? memUnlockedMax
                    : wormUnlockedMax;

    if (btn == B_B || btn == B_SELECT) {
      overlay = OV_NONE;
      playToneAsync(450, 45);
      fullRedraw = true;
    } else if (btn == B_DOWN) {
      levelSelectCursor = (levelSelectCursor + 1) % maxItems;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_UP) {
      levelSelectCursor = (levelSelectCursor + maxItems - 1) % maxItems;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_A) {
      if (levelSelectCursor <= unlockedMax) {
        playToneAsync(980, 60);
        if (state == STATE_GAME_SIMON) {
          simonDiffIdx = levelSelectCursor;
          initSimon();
        } else if (state == STATE_GAME_MEMORICE) {
          memDiffIdx = levelSelectCursor;
          initMemorice();
        } else {
          initWormLevel(levelSelectCursor);
        }
      } else {
        playToneAsync(180, 140);
      }
    }
    return;
  }

  if (overlay == OV_SETTINGS) {
    if (btn == B_B || btn == B_START) {
      overlay = settingsReturn;
      playToneAsync(500, 50);
      fullRedraw = true;
    } else if (btn == B_DOWN) {
      settingsIndex = (settingsIndex + 1) % 3;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_UP) {
      settingsIndex = (settingsIndex + 2) % 3;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_LEFT || btn == B_RIGHT || btn == B_A) {
      if (settingsIndex == 0) {
        if (btn == B_RIGHT && volumenGlobal < 10) { volumenGlobal++; playToneAsync(880, 40); }
        else if (btn == B_LEFT && volumenGlobal > 0) { volumenGlobal--; playToneAsync(440, 40); }
      } else if (settingsIndex == 1) {
        if (btn == B_RIGHT && brightness < 100) { brightness += 10; applyBrightness(); playToneAsync(780, 35); }
        else if (btn == B_LEFT && brightness > 20) { brightness -= 10; applyBrightness(); playToneAsync(520, 35); }
      } else if (settingsIndex == 2) {
        langEN = !langEN;
        playToneAsync(950, 45);
        fullRedraw = true;
        return;
      }
      overlayPartialRedraw = true;
    }
    return;
  }

  if (overlay == OV_CONTROLS) {
    if (btn == B_B || btn == B_A || btn == B_START) {
      overlay = OV_PAUSE;
      playToneAsync(500, 45);
      fullRedraw = true;
    }
    return;
  }

  if (overlay == OV_PAUSE) {
    if (btn == B_START || btn == B_B) {
      overlay = OV_NONE;
      playToneAsync(900, 50);
      fullRedraw = true;
    } else if (btn == B_DOWN) {
      pauseIndex = (pauseIndex + 1) % 5;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_UP) {
      pauseIndex = (pauseIndex + 4) % 5;
      playToneAsync(600, 35);
      overlayPartialRedraw = true;
    } else if (btn == B_A) {
      if (pauseIndex == 0) { overlay = OV_NONE; playToneAsync(900, 50); fullRedraw = true; }
      else if (pauseIndex == 1) { playToneAsync(650, 60); restartCurrentGame(); }
      else if (pauseIndex == 2) { overlay = OV_CONTROLS; playToneAsync(800, 50); fullRedraw = true; }
      else if (pauseIndex == 3) { settingsIndex = 0; settingsReturn = OV_PAUSE; overlay = OV_SETTINGS; playToneAsync(800, 50); fullRedraw = true; }
      else if (pauseIndex == 4) { overlay = OV_NONE; state = STATE_MENU; menuRow = 0; menuAnimOffset = 0; playToneAsync(380, 90); fullRedraw = true; }
    }
    return;
  }

  if (state == STATE_TITLE) {
    if (btn == B_START) {
      doomCodeStep = 0;
      playToneAsync(659, 80); playToneAsync(0, 20); playToneAsync(1046, 150);
      state = STATE_MENU;
      menuRow = 0;
      menuAnimOffset = 0;
      fullRedraw = true;
      return;
    }

    // Secuencia oculta para entrar a DOOM: ABAJO, ABAJO, IZQUIERDA, DERECHA, B, A
    if (btn == DOOM_SECRET_CODE[doomCodeStep]) {
      doomCodeStep++;
      playToneAsync(220 + doomCodeStep * 55, 35);
      if (doomCodeStep >= 6) {
        doomCodeStep = 0;
        tft.forceLandscape320x240();
        tft.fillScreen(C_RED);
        drawCentered("DOOM // UAC ACCESS", 160, 120, C_YELLOW, 2);
        delay(220);
        aqTail = aqHead;
        doomEnter(&tft, BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_SELECT, BTN_START);
        doomAudioMode = true;
        state = STATE_DOOM;
      }
    } else {
      doomCodeStep = (btn == DOOM_SECRET_CODE[0]) ? 1 : 0;
    }
    return;
  }

  if (state == STATE_MENU) {
    if (menuRow == 0) {
      if (btn == B_RIGHT) {
        menuGameIndex = (menuGameIndex + 1) % 3;
        menuAnimOffset = 210;
        playToneAsync(640, 30);
        menuCardsDirty = true;
        partialRedraw = true;
      } else if (btn == B_LEFT) {
        menuGameIndex = (menuGameIndex + 2) % 3;
        menuAnimOffset = -210;
        playToneAsync(640, 30);
        menuCardsDirty = true;
        partialRedraw = true;
      } else if (btn == B_DOWN) {
        menuRow = 1;
        menuAnimOffset = 0;
        playToneAsync(540, 30);
        menuCardsDirty = true;
        menuDockDirty = true;
        menuFooterDirty = true;
        partialRedraw = true;
      } else if (btn == B_A) {
        playToneAsync(1046, 70);
        if (menuGameIndex == 0)      pendingGame = STATE_GAME_SIMON;
        else if (menuGameIndex == 1) pendingGame = STATE_GAME_MEMORICE;
        else                         pendingGame = STATE_GAME_WORM;
        state = STATE_INSTRUCTIONS;
        fullRedraw = true;
      }
    } else {
      if (btn == B_RIGHT || btn == B_LEFT) {
        menuSysIndex = 1 - menuSysIndex;
        playToneAsync(600, 30);
        menuDockDirty = true;
        partialRedraw = true;
      } else if (btn == B_UP) {
        menuRow = 0;
        playToneAsync(640, 30);
        menuCardsDirty = true;
        menuDockDirty = true;
        menuFooterDirty = true;
        partialRedraw = true;
      } else if (btn == B_A) {
        if (menuSysIndex == 0) {
          settingsIndex = 0;
          settingsReturn = OV_NONE;
          overlay = OV_SETTINGS;
          playToneAsync(880, 55);
          fullRedraw = true;
        } else {
          lastSleepToggleMs = millis();
          enterSleepMode();
        }
      }
    }
    return;
  }

  if (state == STATE_INSTRUCTIONS) {
    if (btn == B_A) {
      playToneAsync(1200, 80);
      state = pendingGame;
      wormBgDrawn = false;
      restartCurrentGame();
    } else if (btn == B_B) {
      playToneAsync(400, 60);
      state = STATE_MENU;
      menuRow = 0;
      menuAnimOffset = 0;
      fullRedraw = true;
    }
    return;
  }

  if (btn == B_START) {
    pauseIndex = 0;
    overlay = OV_PAUSE;
    playToneAsync(750, 60);
    fullRedraw = true;
    return;
  }

  if (btn == B_SELECT) {
    if (state == STATE_GAME_SIMON) levelSelectCursor = simonDiffIdx;
    else if (state == STATE_GAME_MEMORICE) levelSelectCursor = memDiffIdx;
    else levelSelectCursor = wormLvlIdx;
    overlay = OV_LEVEL_SELECT;
    playToneAsync(720, 50);
    fullRedraw = true;
    return;
  }

  // --- Controles Juego 1: Notas Musicales ---
  if (state == STATE_GAME_SIMON) {
    if (simonPhase == 3 && btn == B_A) {
      playToneAsync(880, 70);
      initSimon();
      return;
    }
    if (simonPhase != 1) return;

    int chosen = -1;
    if (btn == B_UP) chosen = 0;
    else if (btn == B_RIGHT) chosen = 1;
    else if (btn == B_DOWN) chosen = 2;
    else if (btn == B_LEFT) chosen = 3;
    if (chosen == -1) return;

    simonActivePad = chosen;
    simonTimer = millis() + 170;
    partialRedraw = true;

    if (chosen == simonSeq[simonPlayerIdx]) {
      playToneAsync(SIMON_FREQS[chosen], 140);
      simonPlayerIdx++;
      if (simonPlayerIdx >= simonLen) {
        if (simonRound > simonBest[simonDiffIdx]) {
          simonBest[simonDiffIdx] = simonRound;
        }
        if (simonRound >= 3 && simonDiffIdx + 1 > simonUnlockedMax && simonDiffIdx < 2) {
          simonUnlockedMax = simonDiffIdx + 1;
        }
        simonPhase = 2;
        simonTimer = millis() + 500;
      }
    } else {
      playToneAsync(180, 380);
      simonPhase = 3;
    }
  }

  // --- Controles Juego 2: Memorice ---
  else if (state == STATE_GAME_MEMORICE) {
    if ((memWin || memLoseReason > 0) && btn == B_A) {
      playToneAsync(880, 70);
      if (memWin && memDiffIdx < 2) memDiffIdx++;
      initMemorice();
      return;
    }
    if (memFlippedCount == 2 || memWin || memLoseReason > 0) return;

    if (btn == B_UP || btn == B_DOWN || btn == B_LEFT || btn == B_RIGHT) {
      int oldIdx = memCursorY * memCols + memCursorX;
      if (btn == B_UP)         memCursorY = (memCursorY + memRows - 1) % memRows;
      else if (btn == B_DOWN)  memCursorY = (memCursorY + 1) % memRows;
      else if (btn == B_LEFT)  memCursorX = (memCursorX + memCols - 1) % memCols;
      else if (btn == B_RIGHT) memCursorX = (memCursorX + 1) % memCols;
      int newIdx = memCursorY * memCols + memCursorX;

      playToneAsync(520, 25);
      memDirtyCard1 = oldIdx;
      memDirtyCard2 = newIdx;
      partialRedraw = true;
    }
    else if (btn == B_A) {
      int idx = memCursorY * memCols + memCursorX;
      if (memMatched[idx] || (memFlippedCount == 1 && memFlipped[0] == idx)) {
        playToneAsync(250, 35);
        return;
      }
      memFlipped[memFlippedCount++] = idx;
      playToneAsync(740, 55);
      memDirtyCard1 = idx;
      partialRedraw = true;

      if (memFlippedCount == 2) {
        memMoves++;
        memDirtyTopBar = true;
        int c1 = memFlipped[0], c2 = memFlipped[1];
        if (memCards[c1] == memCards[c2]) {
          memMatched[c1] = true;
          memMatched[c2] = true;
          memFlippedCount = 0;
          playToneAsync(1175, 130);
          bool all = true;
          for (int i = 0; i < memCols * memRows; i++) if (!memMatched[i]) all = false;
          if (all) {
            memWin = true;
            if (memDiffIdx + 1 > memUnlockedMax && memDiffIdx < 2) {
              memUnlockedMax = memDiffIdx + 1;
            }
            playWinJingle();
            fullRedraw = true;
          } else {
            memDirtyCard1 = c1;
            memDirtyCard2 = c2;
          }
        } else {
          if (memMaxMoves > 0 && memMoves >= memMaxMoves) {
            memLoseReason = 1;
            playToneAsync(180, 350);
            fullRedraw = true;
          } else {
            memCheckTimer = millis() + 620;
          }
        }
      }
    }
  }

  // --- Controles Juego 3: Apple Worm ---
  else if (state == STATE_GAME_WORM) {
    if (wormStatus >= 2 && btn == B_A) {
      playToneAsync(900, 60);
      if (wormStatus == 2) initWormLevel(wormLvlIdx + 1);
      else if (wormStatus == 3) initWormLevel(0);
      else initWormLevel(wormLvlIdx);
      return;
    }
    if (wormStatus != 0) return;

    int dx = 0, dy = 0;
    if (btn == B_UP) dy = -1;
    else if (btn == B_DOWN) dy = 1;
    else if (btn == B_LEFT) dx = -1;
    else if (btn == B_RIGHT) dx = 1;
    if (dx == 0 && dy == 0) return;

    int nx = wormBody[0].x + dx;
    int ny = wormBody[0].y + dy;

    if (nx < 0 || nx >= 16 || ny < 0 || ny >= 10 || isWormWall(nx, ny)) {
      playToneAsync(200, 35);
      return;
    }
    for (int i = 0; i < wormLen; i++) {
      if (wormBody[i].x == nx && wormBody[i].y == ny) { playToneAsync(200, 35); return; }
    }

    prevWormLen = wormLen;
    for (int i = 0; i < wormLen; i++) prevWormBody[i] = wormBody[i];
    prevWormAppleCount = wormAppleCount;

    int ateIdx = -1;
    for (int a = 0; a < wormAppleCount; a++) {
      if (wormApples[a].x == nx && wormApples[a].y == ny) { ateIdx = a; break; }
    }

    int newLen = (ateIdx >= 0 && wormLen < 16) ? wormLen + 1 : wormLen;
    for (int i = newLen - 1; i > 0; i--) wormBody[i] = wormBody[i - 1];
    wormBody[0] = {(int8_t)nx, (int8_t)ny};
    wormLen = newLen;

    if (ateIdx >= 0) {
      for (int a = ateIdx; a < wormAppleCount - 1; a++) wormApples[a] = wormApples[a + 1];
      wormAppleCount--;
      if (wormAppleCount == 0) {
        playToneAsync(1046, 60); playToneAsync(1568, 100);
      } else {
        playToneAsync(1320, 80);
      }
    } else {
      playToneAsync(480, 25);
    }

    if (wormStepsLeft > 0) wormStepsLeft--;

    const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
    if (nx == lv.portal.x && ny == lv.portal.y && wormAppleCount == 0) {
      if (wormLvlIdx + 1 > wormUnlockedMax && wormLvlIdx < WORM_LEVEL_COUNT - 1) {
        wormUnlockedMax = wormLvlIdx + 1;
      }
      wormStatus = (wormLvlIdx == WORM_LEVEL_COUNT - 1) ? 3 : 2;
      playWinJingle();
      fullRedraw = true;
      return;
    }

    if (!isWormSupported()) {
      wormStatus = 1;
      wormFallTimer = millis() + 90;
      wormStepDirty = true;
      partialRedraw = true;
    } else if (wormStepsLeft == 0) {
      wormStatus = 4;
      playToneAsync(180, 320);
      fullRedraw = true;
    } else {
      wormStepDirty = true;
      partialRedraw = true;
    }
  }
}

void updateSystem() {
  if (state == STATE_SLEEP || state == STATE_DOOM) return;

  unsigned long now = millis();
  unsigned long dtMs = (lastLoopMs > 0 && now >= lastLoopMs) ? (now - lastLoopMs) : 16UL;
  lastLoopMs = now;

  devLoopCounter++;
  if (now - devFpsSampleMs >= 500) {
    devMeasuredHz = (int)((devLoopCounter * 1000UL) / max(1UL, now - devFpsSampleMs));
    devLoopCounter = 0;
    devFpsSampleMs = now;
  }

  // Atajo oculto en Menu Principal: SELECT + B mantenido 1.0 s
  if (state == STATE_MENU && overlay == OV_NONE) {
    bool selHeld = (digitalRead(BTN_SELECT) == LOW);
    bool bHeld   = (digitalRead(BTN_B) == LOW);
    if (selHeld && bHeld) {
      if (menuDevHoldStartMs == 0) {
        menuDevHoldStartMs = now;
      } else if (now - menuDevHoldStartMs >= 1000) {
        menuDevHoldStartMs = 0;
        openDevMonitor(now);
        return;
      }
    } else {
      menuDevHoldStartMs = 0;
    }
  } else {
    menuDevHoldStartMs = 0;
  }

  if (state == STATE_MENU && overlay == OV_NONE && menuAnimOffset != 0) {
    if (menuAnimOffset > 0) {
      menuAnimOffset = max(0, menuAnimOffset - 42);
    } else {
      menuAnimOffset = min(0, menuAnimOffset + 42);
    }
    menuCardsDirty = true;
    partialRedraw = true;
  }

  if (overlay != OV_NONE) {
    if (overlay == OV_DEV_MONITOR) {
      bool bHeld = (digitalRead(BTN_B) == LOW);
      if (devWaitBRelease) {
        if (!bHeld) devWaitBRelease = false;
      } else if (bHeld) {
        if (devBHoldStartMs == 0) {
          devBHoldStartMs = now;
        }
        unsigned long heldMs = now - devBHoldStartMs;
        if (heldMs >= 1200) {
          devBHoldStartMs = 0;
          lastDevHoldStep = -1;
          devWaitBRelease = true;
          btnLastState[B_B] = LOW;
          btnLastDebounce[B_B] = now;
          playToneAsync(523, 50);
          playToneAsync(392, 70);

          if (devBtnTestActive) {
            // Sale solo del modo Prueba de Botones y vuelve a la navegación del Monitor
            devBtnTestActive = false;
            overlayPartialRedraw = true;
          } else {
            // Sale del Monitor de Sistema completo
            overlay = OV_NONE;
            fullRedraw = true;
            return;
          }
        }
        int step = (int)((heldMs * 20) / 1200);
        if (step != lastDevHoldStep) {
          lastDevHoldStep = step;
          overlayPartialRedraw = true;
        }
      } else if (devBHoldStartMs != 0) {
        devBHoldStartMs = 0;
        lastDevHoldStep = -1;
        overlayPartialRedraw = true;
      }

      uint8_t mask = 0;
      if (devBtnTestActive) {
        for (int i = 0; i < 8; i++) {
          if (digitalRead(BTN_PINS[i]) == LOW) mask |= (1 << i);
        }
      }
      if (mask != lastDevBtnMask || (now - lastDevUpdateMs >= 200)) {
        lastDevBtnMask = mask;
        lastDevUpdateMs = now;
        overlayPartialRedraw = true;
      }
    }
    // Congelar exactamente el reloj de Memorice mientras cualquier overlay esté abierto
    if (state == STATE_GAME_MEMORICE && memTimeLimit > 0 && !memWin && memLoseReason == 0) {
      memStartMs += dtMs;
    }
    return;
  }

  if (state == STATE_BOOT) {
    unsigned long elapsed = now - bootStartMs;
    if (!bootJingleSent && elapsed > 180) {
      bootJingleSent = true;
      playBootJingle();
    }

    // Atajo oculto en Boot: SELECT + B
    if (!bootBiosTriggered && (digitalRead(BTN_SELECT) == LOW) && (digitalRead(BTN_B) == LOW)) {
      bootBiosTriggered = true;
      playToneAsync(1046, 55);
      playToneAsync(1318, 85);
      partialRedraw = true;
    }

    int pct = min(100, (int)((elapsed * 100) / 1600));
    if (pct / 5 != lastBootStep || bootBiosTriggered != prevBootBiosTriggered) {
      lastBootStep = pct / 5;
      partialRedraw = true;
    }
    if (elapsed >= 1900) {
      if (bootBiosTriggered) {
        state = STATE_MENU;
        menuRow = 0;
        menuAnimOffset = 0;
        openDevMonitor(now);
      } else {
        state = STATE_TITLE;
        doomCodeStep = 0;
        lastTitleBlink = true;
        fullRedraw = true;
      }
    }
  }
  else if (state == STATE_TITLE) {
    bool blink = ((now / 450) % 2) == 0;
    if (blink != lastTitleBlink) {
      lastTitleBlink = blink;
      partialRedraw = true;
    }
  }
  else if (state == STATE_GAME_SIMON) {
    uint16_t sDur, gDur;
    getSimonStepTiming(sDur, gDur);

    if (simonPhase == 0) {
      if (simonActivePad != -1 && now >= simonTimer) {
        simonActivePad = -1;
        simonTimer = now + gDur;
        partialRedraw = true;
      } else if (simonActivePad == -1 && now >= simonTimer) {
        if (simonShowIdx < simonLen) {
          int pad = simonSeq[simonShowIdx++];
          simonActivePad = pad;
          playToneAsync(SIMON_FREQS[pad], sDur - 15);
          simonTimer = now + sDur;
        } else {
          simonPhase = 1;
          simonPlayerIdx = 0;
        }
        partialRedraw = true;
      }
    } else if (simonPhase == 1) {
      if (simonActivePad != -1 && now >= simonTimer) {
        simonActivePad = -1;
        partialRedraw = true;
      }
    } else if (simonPhase == 2 && now >= simonTimer) {
      int batch = getSimonBatchSize();
      for (int i = 0; i < batch && simonLen < 128; i++) {
        simonSeq[simonLen++] = random(0, 4);
      }
      simonRound++;
      simonPhase = 0;
      simonShowIdx = 0;
      simonActivePad = -1;
      simonTimer = now + 240;
      partialRedraw = true;
    }
  }
  else if (state == STATE_GAME_MEMORICE) {
    if (memFlippedCount == 2 && now >= memCheckTimer) {
      memDirtyCard1 = memFlipped[0];
      memDirtyCard2 = memFlipped[1];
      memFlippedCount = 0;
      playToneAsync(320, 45);
      partialRedraw = true;
    }
    if (!memWin && memLoseReason == 0 && memTimeLimit > 0) {
      int elapsed = (now - memStartMs) / 1000;
      int rem = max(0, memTimeLimit - elapsed);
      if (rem != memLastSecShown) {
        memLastSecShown = rem;
        memDirtyTopBar = true;
        partialRedraw = true;
      }
      if (rem == 0) {
        memLoseReason = 2;
        playToneAsync(180, 350);
        fullRedraw = true;
      }
    }
  }
  else if (state == STATE_GAME_WORM) {
    if (wormStatus == 1 && now >= wormFallTimer) {
      prevWormLen = wormLen;
      for (int i = 0; i < wormLen; i++) prevWormBody[i] = wormBody[i];
      prevWormAppleCount = wormAppleCount;

      for (int i = 0; i < wormLen; i++) wormBody[i].y++;

      for (int i = 0; i < wormLen; i++) {
        if (wormBody[i].y >= 10) {
          playToneAsync(160, 260);
          initWormLevel(wormLvlIdx);
          return;
        }
      }
      const WormLevelDef& lv = WORM_LEVELS[wormLvlIdx];
      if (wormBody[0].x == lv.portal.x && wormBody[0].y == lv.portal.y && wormAppleCount == 0) {
        if (wormLvlIdx + 1 > wormUnlockedMax && wormLvlIdx < WORM_LEVEL_COUNT - 1) {
          wormUnlockedMax = wormLvlIdx + 1;
        }
        wormStatus = (wormLvlIdx == WORM_LEVEL_COUNT - 1) ? 3 : 2;
        playWinJingle();
        fullRedraw = true;
        return;
      }
      if (isWormSupported()) {
        if (wormStepsLeft == 0) {
          wormStatus = 4;
          playToneAsync(180, 320);
          fullRedraw = true;
        } else {
          wormStatus = 0;
          playToneAsync(280, 30);
          wormStepDirty = true;
          partialRedraw = true;
        }
      } else {
        wormFallTimer = now + 90;
        wormStepDirty = true;
        partialRedraw = true;
      }
    }
  }
}

void renderFrame() {
  if (state == STATE_SLEEP || state == STATE_DOOM) return;

  if (state != STATE_GAME_WORM) {
    wormBgDrawn = false;
  }

  if (fullRedraw) {
    fullRedraw = false;
    partialRedraw = false;
    overlayPartialRedraw = false;
    menuCardsDirty = false;
    menuDockDirty = false;
    menuFooterDirty = false;
    memDirtyCard1 = -1;
    memDirtyCard2 = -1;
    memDirtyTopBar = false;
    wormStepDirty = false;

    tft.forceLandscape320x240();

    if (state == STATE_BOOT) {
      prevBootBiosTriggered = bootBiosTriggered;
      drawBoot(max(0, lastBootStep * 5));
    }
    else if (state == STATE_TITLE) drawTitle(lastTitleBlink);
    else if (state == STATE_MENU) drawMenu();
    else if (state == STATE_INSTRUCTIONS) {
      tft.fillScreen(C_BLACK);
      drawGameGuideCard(pendingGame, langEN ? "[A] Play    [B] Back" : "[A] Jugar   [B] Volver");
    }
    else if (state == STATE_GAME_SIMON) drawSimon();
    else if (state == STATE_GAME_MEMORICE) drawMemorice();
    else if (state == STATE_GAME_WORM) drawWorm();

    if (overlay != OV_NONE) {
      wormBgDrawn = false;
      if (overlay == OV_PAUSE) drawPauseOverlay();
      else if (overlay == OV_CONTROLS) {
        drawGameGuideCard(state, langEN ? "Back [B]" : "Volver [B]");
      }
      else if (overlay == OV_SETTINGS) drawSettingsOverlay();
      else if (overlay == OV_LEVEL_SELECT) drawLevelSelectOverlay();
      else if (overlay == OV_DEV_MONITOR) drawDevMonitorOverlay();
    }
  }
  else if (overlay != OV_NONE && overlayPartialRedraw) {
    overlayPartialRedraw = false;
    tft.forceLandscape320x240();

    if (overlay == OV_PAUSE) drawPauseItems();
    else if (overlay == OV_SETTINGS) drawSettingsBody();
    else if (overlay == OV_LEVEL_SELECT) drawLevelSelectList();
    else if (overlay == OV_DEV_MONITOR) drawDevMonitorDynamic();
  }
  else if (partialRedraw && overlay == OV_NONE) {
    partialRedraw = false;
    tft.forceLandscape320x240();

    if (state == STATE_BOOT) {
      if (bootBiosTriggered != prevBootBiosTriggered) {
        prevBootBiosTriggered = bootBiosTriggered;
        drawBootSubtitle(bootBiosTriggered);
      }
      drawBootBar(lastBootStep * 5);
    }
    else if (state == STATE_TITLE) {
      drawTitleBlink(lastTitleBlink);
    }
    else if (state == STATE_MENU) {
      if (menuCardsDirty)  { menuCardsDirty = false;  drawMenuCarouselAndDots(); }
      if (menuDockDirty)   { menuDockDirty = false;   drawMenuDock(); }
      if (menuFooterDirty) { menuFooterDirty = false; drawMenuFooter(); }
    }
    else if (state == STATE_GAME_SIMON) {
      drawSimonDynamic(false);
    }
    else if (state == STATE_GAME_MEMORICE) {
      if (memDirtyTopBar) { memDirtyTopBar = false; drawMemoriceTopBar(); }
      if (memDirtyCard1 >= 0) { drawMemoriceSingleCard(memDirtyCard1); memDirtyCard1 = -1; }
      if (memDirtyCard2 >= 0) { drawMemoriceSingleCard(memDirtyCard2); memDirtyCard2 = -1; }
    }
    else if (state == STATE_GAME_WORM) {
      if (wormStepDirty) { wormStepDirty = false; drawWormStep(); }
    }
  }
}

// ============================================================================
// 10. SETUP Y LOOP PRINCIPAL (NÚCLEO 0)
// ============================================================================
void setup() {
  for (int i = 0; i < 8; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);

  pinMode(TFT_BL_PIN, OUTPUT);
  applyBrightness();

  tft.init();
  tft.setRotation(3); // 320x240 horizontal
  tft.forceLandscape320x240();
  initColors();

  tft.fillScreen(C_BLACK);

  randomSeed(analogRead(28));
  bootStartMs = millis();
  lastLoopMs = bootStartMs;
  devFpsSampleMs = bootStartMs;
  bootBiosTriggered = false;
  prevBootBiosTriggered = false;
  fullRedraw = true;
}

void loop() {
  unsigned long now = millis();
  bool selHeld = (digitalRead(BTN_SELECT) == LOW);
  bool staHeld = (digitalRead(BTN_START) == LOW);

  if (state == STATE_SLEEP) {
    if (staHeld && !selHeld && (now - lastSleepToggleMs > 600)) {
      lastSleepToggleMs = now;
      wakeFromSleepMode();
    }
    delay(40);
    return;
  }

  // Verificar limitador parental de tiempo si está encendido (ON)
  if (sessionLimitEnabled && state != STATE_BOOT) {
    unsigned long limitTotalMs = (unsigned long)sessionLimitMinutes * 60000UL;
    if (now - sessionLimitStartMs >= limitTotalMs) {
      triggerSessionLimitReached();
      return;
    }
  }

  if (state != STATE_BOOT && selHeld && staHeld && (now - lastSleepToggleMs > 500)) {
    lastSleepToggleMs = now;
    enterSleepMode();
    return;
  }

  if (state == STATE_DOOM) {
    if (!doomTick()) {
      doomAudioMode = false;
      for (int i = 0; i < 8; i++) {
        btnLastState[i] = digitalRead(BTN_PINS[i]);
        btnLastDebounce[i] = millis();
      }
      state = STATE_TITLE;
      doomCodeStep = 0;
      lastTitleBlink = true;
      fullRedraw = true;
    }
    return;
  }

  ButtonId btn = pollButton();
  if (btn != B_NONE) handleInput(btn);

  updateSystem();
  renderFrame();
  delay(10);
}