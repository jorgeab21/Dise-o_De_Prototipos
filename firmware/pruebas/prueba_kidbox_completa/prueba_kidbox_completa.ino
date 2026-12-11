// KIDBOX - PRUEBA COMPLETA DE LA PLACA SOLDADA (v1.0)
//
// Recorre todo el hardware en 5 etapas:
//   1/5 Encendido  -> pantalla verde + DO-MI-SOL-DO (la placa arrancó bien)
//                     No necesita SW10: sin él, 3V3_EN queda en ON por su pull-up interno.
//   2/5 Pantalla   -> colores puros, marco de bordes y brillo por PWM (GP26)
//   3/5 Audio      -> tono solo IZQUIERDO, solo DERECHO y ambos (jack estéreo)
//   4/5 Botones    -> dibujo de la consola: aprieta los 8 botones (cada uno dice su nombre)
//   5/5 Volumen    -> melodía; A sube, B baja, START repite toda la prueba
// Temperatura del chip por Monitor Serie (115200) al inicio y cada 5 s.
//
// Núcleo 0: pantalla, botones y orden de las etapas.
// Núcleo 1: sintetizador de audio (I2S) que nunca se detiene.
//
// Placa: Generic RP2350 (core Philhower). Librerías: Adafruit ILI9341 + GFX.
// Pines = netlist de la PCB (ESPECIFICACION.md).

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <I2S.h>
#include "voces.h"   // "up", "down", ... grabadas con la voz de Windows (22050 Hz)

// ---------- Pantalla ----------
#define TFT_CS   0
#define TFT_RST  1
#define TFT_DC   2
#define TFT_MOSI 3
#define TFT_SCK  6
#define TFT_LED  26
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);   // &SPI explícito: CS=0 confunde al compilador

// ---------- Botones (todos a GND, pull-up interno) ----------
const int N_BTN = 8;
const int   BTN_PIN[N_BTN] = {18, 16, 17, 19, 12, 13, 14, 15};
const char* BTN_NOM[N_BTN] = {"ARRIBA", "ABAJO", "IZQUIERDA", "DERECHA", "SELECT", "START", "B", "A"};
const char* BTN_COR[N_BTN] = {"U", "D", "L", "R", "SEL", "STA", "B", "A"};
// Posición en pantalla, parecida a la consola real
const int   BTN_X[N_BTN]   = {60, 60, 30, 90, 110, 210, 255, 290};
const int   BTN_Y[N_BTN]   = {110, 170, 140, 140, 205, 205, 155, 125};
enum { UP, DOWN, LEFT, RIGHT, SELECT, START, B, A };

bool estado[N_BTN];        // apretado ahora
bool probado[N_BTN];       // se apretó al menos una vez
bool pegadoInicio[N_BTN];  // ya estaba apretado al encender (¿soldadura en corto?)

// ---------- Audio (compartido con el núcleo 1) ----------
I2S i2s(OUTPUT);
const int RATE = 22050;         // igual que las voces grabadas
const int NIVELES = 10;
const float VOL_MAX = 16000;    // ~50% del DAC: tope por seguridad de los niños
volatile int   nivel = 2;       // volumen 0..10
volatile float freq = 0;        // 0 = silencio
volatile int   canal = 0;       // 0 = ambos, 1 = solo izquierdo, 2 = solo derecho
volatile int   voz = -1;        // >= 0: decir el nombre de ese botón

// Melodía de la etapa 5: "Estrellita" (dominio público). 0 = silencio.
const float NOTAS[] = {262, 262, 392, 392, 440, 440, 392, 0,
                       349, 349, 330, 330, 294, 294, 262, 0};
const char* NOMBRES[] = {"DO", "DO", "SOL", "SOL", "LA", "LA", "SOL", "-",
                         "FA", "FA", "MI", "MI", "RE", "RE", "DO", "-"};
const int N_NOTAS = sizeof(NOTAS) / sizeof(NOTAS[0]);

int etapa = 4;   // loop() parte en la etapa 4 (las 1-3 van en setup)

// ---------- Temperatura del chip ----------
float tInicial = 0, tMax = 0;

float temperatura() {
  float s = 0;
  for (int k = 0; k < 8; k++) s += analogReadTemp();
  return s / 8.0;
}

void imprimirTemp() {
  float t = temperatura();
  if (t > tMax) tMax = t;
  Serial.print("T = "); Serial.print(t, 1);
  Serial.print(" C   (inicio "); Serial.print(tInicial, 1);
  Serial.print(", max "); Serial.print(tMax, 1); Serial.print(")");
  if (t - tInicial > 8 || t > 50) Serial.print("   <<< SUBE DEMASIADO: desconecta el USB");
  Serial.println();
}

// =================== AYUDAS DE PANTALLA ===================
void textoCentrado(const char* s, int y, int tam, uint16_t color) {
  tft.setTextSize(tam);
  tft.setTextColor(color);
  tft.setCursor((320 - (int)strlen(s) * 6 * tam) / 2, y);
  tft.print(s);
}

void encabezado(const char* titulo) {
  tft.fillScreen(ILI9341_BLACK);
  tft.fillRect(0, 0, 320, 26, ILI9341_NAVY);
  textoCentrado(titulo, 5, 2, ILI9341_WHITE);
  Serial.println(titulo);
}

void tono(float f, int ms) { freq = f; delay(ms); }

// =================== ETAPAS 1-3 (una vez, al encender) ===================
void etapaEncendido() {
  tft.fillScreen(ILI9341_GREEN);
  textoCentrado("ENCENDIDO", 95, 4, ILI9341_BLACK);
  textoCentrado("Prueba 1/5: la placa arranco bien", 145, 1, ILI9341_BLACK);
  Serial.println("Prueba 1/5: encendido");
  delay(300);                         // deja que el núcleo 1 arranque el I2S
  tono(523, 150); tono(659, 150); tono(784, 150); tono(1047, 350); tono(0, 600);
}

void etapaPantalla() {
  const uint16_t colores[] = {ILI9341_RED, ILI9341_GREEN, ILI9341_BLUE, ILI9341_WHITE, ILI9341_BLACK};
  const char* nombres[]    = {"ROJO", "VERDE", "AZUL", "BLANCO", "NEGRO"};
  Serial.println("Prueba 2/5: pantalla");
  for (int i = 0; i < 5; i++) {
    tft.fillScreen(colores[i]);
    textoCentrado(nombres[i], 110, 3, i == 3 ? ILI9341_BLACK : ILI9341_WHITE);
    delay(700);
  }

  // Marco: si se ven los 4 bordes, no faltan pixeles ni filas/columnas
  tft.fillScreen(ILI9341_BLACK);
  tft.drawRect(0, 0, 320, 240, ILI9341_RED);
  tft.drawRect(1, 1, 318, 238, ILI9341_RED);
  textoCentrado("Prueba 2/5: pantalla", 80, 2, ILI9341_WHITE);
  textoCentrado("Se ven los 4 bordes rojos?", 115, 2, ILI9341_YELLOW);
  delay(2500);

  // Brillo por PWM en GP26: debe bajar y subir suave
  textoCentrado("Brillo: baja y sube", 150, 2, ILI9341_CYAN);
  for (int v = 255; v >= 15; v -= 5) { analogWrite(TFT_LED, v); delay(20); }
  for (int v = 15; v <= 255; v += 5) { analogWrite(TFT_LED, v); delay(20); }
  analogWrite(TFT_LED, 255);
  delay(400);
}

void etapaAudio() {
  encabezado("Prueba 3/5: audifonos");
  const char* textos[] = {"Solo IZQUIERDO", "Solo DERECHO", "AMBOS lados"};
  const int canales[]  = {1, 2, 0};
  for (int i = 0; i < 3; i++) {
    freq = 0; delay(150);             // silencio antes de cambiar de canal (sin "clic")
    canal = canales[i];
    tft.fillRect(0, 90, 320, 40, ILI9341_BLACK);
    textoCentrado(textos[i], 100, 3, ILI9341_CYAN);
    Serial.println(textos[i]);
    tono(440, 1500);
  }
  freq = 0;
  canal = 0;
  delay(300);
}

// =================== ETAPA 4: BOTONES ===================
void dibujarBoton(int i) {
  uint16_t relleno = estado[i] ? ILI9341_YELLOW : (probado[i] ? ILI9341_GREEN : ILI9341_DARKGREY);
  tft.fillCircle(BTN_X[i], BTN_Y[i], 15, relleno);
  tft.drawCircle(BTN_X[i], BTN_Y[i], 15, ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_BLACK);
  tft.setCursor(BTN_X[i] - (int)strlen(BTN_COR[i]) * 3, BTN_Y[i] - 3);
  tft.print(BTN_COR[i]);
}

void mostrarProgreso(int n) {
  tft.fillRect(0, 50, 320, 20, ILI9341_BLACK);
  char buf[32];
  snprintf(buf, sizeof(buf), "Probados: %d / %d", n, N_BTN);
  textoCentrado(buf, 52, 2, n == N_BTN ? ILI9341_GREEN : ILI9341_WHITE);
}

void entrarBotones() {
  encabezado("Prueba 4/5: botones");
  textoCentrado("Aprieta los 8 botones (cada uno dice su nombre)", 34, 1, ILI9341_LIGHTGREY);
  textoCentrado("A + B juntos 2 s = saltar", 75, 1, ILI9341_DARKGREY);

  // Aviso si algún botón ya estaba apretado al encender (posible corto)
  String pegados = "";
  for (int i = 0; i < N_BTN; i++) if (pegadoInicio[i]) pegados += String(BTN_NOM[i]) + " ";
  if (pegados.length() > 0) {
    tft.setTextSize(1);
    tft.setTextColor(ILI9341_RED);
    tft.setCursor(5, 228);
    tft.print("OJO, apretado al encender: " + pegados);
    Serial.println("OJO, apretado al encender (revisar soldadura): " + pegados);
  }

  for (int i = 0; i < N_BTN; i++) { estado[i] = false; probado[i] = false; dibujarBoton(i); }
  mostrarProgreso(0);
}

void loopBotones() {
  int cuantos = 0;
  for (int i = 0; i < N_BTN; i++) {
    bool ahora = (digitalRead(BTN_PIN[i]) == LOW);
    if (ahora != estado[i]) {
      estado[i] = ahora;
      if (ahora) {
        voz = i;                       // dice "up", "a", "start"...
        if (!probado[i]) {
          probado[i] = true;
          Serial.print("Boton OK: "); Serial.print(BTN_NOM[i]);
          Serial.print(" (GP"); Serial.print(BTN_PIN[i]); Serial.println(")");
        }
      }
      dibujarBoton(i);
    }
    if (probado[i]) cuantos++;
  }

  static int cuantosAntes = -1;
  if (cuantos != cuantosAntes) { cuantosAntes = cuantos; mostrarProgreso(cuantos); }

  // Atajo: mantener A + B juntos 2 s salta esta etapa (por si un botón no responde)
  static unsigned long tAB = 0;
  if (estado[A] && estado[B]) {
    if (tAB == 0) tAB = millis();
    else if (millis() - tAB > 2000) {
      String faltan = "";
      for (int i = 0; i < N_BTN; i++) if (!probado[i]) faltan += String(BTN_NOM[i]) + " ";
      tft.fillRect(0, 75, 320, 30, ILI9341_BLACK);
      textoCentrado(faltan.length() ? ("NO PROBADO: " + faltan).c_str() : "BOTONES OK", 80, 1, ILI9341_RED);
      Serial.println("Etapa saltada. No probados: " + (faltan.length() ? faltan : String("ninguno")));
      delay(2500);
      tAB = 0;
      cuantosAntes = -1;
      entrarVolumen();
      etapa = 5;
      return;
    }
  } else {
    tAB = 0;
  }

  // Todos probados y ninguno apretado -> siguiente etapa
  bool alguno = false;
  for (int i = 0; i < N_BTN; i++) alguno |= estado[i];
  if (cuantos == N_BTN && !alguno) {
    delay(700);                        // deja terminar la última palabra
    textoCentrado("BOTONES OK", 80, 2, ILI9341_GREEN);
    Serial.println("Los 8 botones OK");
    delay(1500);
    cuantosAntes = -1;
    entrarVolumen();
    etapa = 5;
  }
}

// =================== ETAPA 5: VOLUMEN ===================
int notaIdx = 0;
bool enNota = false;
unsigned long tNota = 0;
bool aAntes = false, bAntes = false, startAntes = false;

void dibujarVolumen() {
  for (int i = 0; i < NIVELES; i++) {
    uint16_t color = ILI9341_DARKGREY;
    if (i < nivel) color = (i < 7) ? ILI9341_GREEN : ILI9341_ORANGE;
    tft.fillRect(50 + i * 22, 150, 20, 30, color);
  }
  tft.fillRect(0, 190, 320, 20, ILI9341_BLACK);
  char buf[20];
  snprintf(buf, sizeof(buf), "Volumen %d / %d", nivel, NIVELES);
  textoCentrado(buf, 192, 2, ILI9341_WHITE);
}

void entrarVolumen() {
  encabezado("Prueba 5/5: volumen");
  textoCentrado("A = subir   B = bajar", 36, 2, ILI9341_LIGHTGREY);
  textoCentrado("START = repetir toda la prueba", 58, 1, ILI9341_LIGHTGREY);
  dibujarVolumen();
  notaIdx = N_NOTAS - 1;
  enNota = false;
  tNota = millis();
  aAntes = bAntes = startAntes = true;   // ignora botones que sigan apretados al entrar
}

void loopVolumen() {
  // Melodía sin bloquear: 400 ms de nota + 80 ms de pausa
  unsigned long t = millis() - tNota;
  if (enNota && t >= 400) {
    freq = 0; enNota = false; tNota = millis();
  } else if (!enNota && t >= 80) {
    notaIdx = (notaIdx + 1) % N_NOTAS;
    freq = NOTAS[notaIdx]; enNota = true; tNota = millis();
    tft.fillRect(0, 85, 320, 40, ILI9341_BLACK);
    textoCentrado(NOMBRES[notaIdx], 90, 4, ILI9341_CYAN);
  }

  bool a = digitalRead(BTN_PIN[A]) == LOW;
  bool b = digitalRead(BTN_PIN[B]) == LOW;
  bool st = digitalRead(BTN_PIN[START]) == LOW;
  if (a && !aAntes && nivel < NIVELES) { nivel++; dibujarVolumen(); Serial.print("Volumen: "); Serial.println(nivel); }
  if (b && !bAntes && nivel > 0)       { nivel--; dibujarVolumen(); Serial.print("Volumen: "); Serial.println(nivel); }
  if (st && !startAntes) {
    freq = 0;
    delay(200);
    rp2040.reboot();                   // reinicia: vuelve a la etapa 1
  }
  aAntes = a; bAntes = b; startAntes = st;
}

// =================== NÚCLEO 0 ===================
void setup() {
  Serial.begin(115200);
  tInicial = tMax = temperatura();
  Serial.print("Temperatura inicial: "); Serial.print(tInicial, 1); Serial.println(" C");

  for (int i = 0; i < N_BTN; i++) {
    pinMode(BTN_PIN[i], INPUT_PULLUP);
  }
  delay(5);
  for (int i = 0; i < N_BTN; i++) pegadoInicio[i] = (digitalRead(BTN_PIN[i]) == LOW);

  analogWrite(TFT_LED, 255);          // luz de fondo al máximo

  SPI.setTX(TFT_MOSI);
  SPI.setSCK(TFT_SCK);
  SPI.setRX(4);                       // GP4 libre (así no toca GP16 = botón abajo)
  tft.begin();
  tft.setRotation(3);                 // J3 a la izquierda, como en la PCB

  etapaEncendido();
  etapaPantalla();
  etapaAudio();
  entrarBotones();
}

void loop() {
  if (etapa == 4) loopBotones();
  else            loopVolumen();
  delay(10);                          // también sirve de anti-rebote

  static unsigned long tTemp = 0;
  if (millis() - tTemp >= 5000) { tTemp = millis(); imprimirTemp(); }
}

// =================== NÚCLEO 1: SINTETIZADOR ===================
void setup1() {
  i2s.setBCLK(20);                    // LCK queda en GP21 automáticamente
  i2s.setDATA(22);
  i2s.setBitsPerSample(16);
  if (!i2s.begin(RATE)) {
    while (true) { Serial.println("I2S ERROR"); delay(1000); }
  }
  Serial.println("I2S OK");
}

float fase = 0, ampSuave = 0, fUltima = 440;

void loop1() {
  // Voz: reproduce la palabra grabada, con el mismo volumen que los tonos
  int v = voz;
  if (v >= 0) {
    voz = -1;
    float g = (VOL_MAX * nivel / NIVELES) / 32000.0f;
    const int16_t* d = VOZ[v];
    for (int i = 0; i < VOZ_LARGO[v]; i++) {
      if (voz >= 0) break;             // si aprietan otro botón, corta y dice el nuevo
      int16_t s = (int16_t)(d[i] * g);
      i2s.write16(s, s);
    }
    return;
  }

  for (int k = 0; k < 64; k++) {
    float f = freq;
    int c = canal;
    if (f > 0) fUltima = f;
    float objetivo = (f > 0) ? VOL_MAX * nivel / NIVELES : 0;
    ampSuave += (objetivo - ampSuave) * 0.002f;      // sube/baja suave, sin "clics"

    fase += 2.0f * PI * fUltima / RATE;
    if (fase > 2.0f * PI) fase -= 2.0f * PI;
    int16_t s = (int16_t)(ampSuave * sinf(fase));

    i2s.write16(c == 2 ? 0 : s,       // izquierdo
                c == 1 ? 0 : s);      // derecho
  }
}
