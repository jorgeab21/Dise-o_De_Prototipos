// =====================================================================
// KIDBOX - PRUEBA DE PANTALLA con checks y temperatura (módulo + pantalla)
// Placa: Generic RP2350 (core Philhower). Monitor Serie a 115200.
// Conexión (igual que la PCB): CS=GP0, RESET=GP1, DC=GP2, MOSI=GP3,
// SCK=GP6, LED=GP26, VCC=3V3 (pin 36), GND. SDO y T_* sin conectar.
//
// Checks antes de encender la pantalla:
//   [1] Ningún pin de la pantalla en corto a GND (con pull-up debe leer 1).
//   [2] Sin puentes entre los 5 pines de señal (baja UNO y los demás siguen en 1).
// Prueba visual (tú confirmas mirando):
//   [3] Rojo, verde, azul, blanco y negro de pantalla completa.
//   [4] Marco de 1 píxel en el borde exacto + rejilla: se ven los 4 bordes.
//   [5] Orientación: "ARRIBA" arriba con la tira de la pantalla a la IZQUIERDA.
//   [6] Brillo por PWM (GP26): baja y sube.
// Después: temperatura cada 2 s en el Monitor Serie y en la pantalla.
// =====================================================================
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>

#define TFT_CS   0
#define TFT_RST  1
#define TFT_DC   2
#define TFT_MOSI 3
#define TFT_SCK  6
#define TFT_LED  26

Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);   // &SPI explícito: CS=GP0 es ambiguo

const int N = 5;
const int   PIN[N] = {TFT_CS, TFT_RST, TFT_DC, TFT_MOSI, TFT_SCK};
const char* NOM[N] = {"GP0 CS", "GP1 RESET", "GP2 DC", "GP3 MOSI", "GP6 SCK"};

float tInicial = 0, tMax = 0;
int fallas = 0;

float temperatura() {
  float s = 0;
  for (int k = 0; k < 8; k++) s += analogReadTemp();
  return s / 8.0;
}

// [1] Corto a GND
int checkCortoGND() {
  int malos = 0;
  Serial.println("\n[1] Pines de la pantalla con pull-up (debe leer 1):");
  for (int i = 0; i < N; i++) pinMode(PIN[i], INPUT_PULLUP);
  delay(5);
  for (int i = 0; i < N; i++) {
    if (digitalRead(PIN[i]) == LOW) {
      Serial.print("   FALLA: "); Serial.print(NOM[i]);
      Serial.println(" lee 0 -> corto a GND (cable/soldadura)");
      malos++;
    }
  }
  if (malos == 0) Serial.println("   OK, los 5 leen 1.");
  return malos;
}

// [2] Puentes entre señales
int checkPuentes() {
  int malos = 0;
  Serial.println("\n[2] Puentes entre señales de la pantalla:");
  for (int i = 0; i < N; i++) {
    pinMode(PIN[i], OUTPUT);
    digitalWrite(PIN[i], LOW);
    delayMicroseconds(200);
    for (int j = 0; j < N; j++) {
      if (j != i && digitalRead(PIN[j]) == LOW) {
        Serial.print("   FALLA: puente entre "); Serial.print(NOM[i]);
        Serial.print(" y "); Serial.println(NOM[j]);
        malos++;
      }
    }
    pinMode(PIN[i], INPUT_PULLUP);
    delay(2);
  }
  if (malos == 0) Serial.println("   OK, sin puentes.");
  return malos;
}

void pausa(const char* txt, int ms) {
  Serial.print("   "); Serial.println(txt);
  delay(ms);
}

void pruebaVisual() {
  Serial.println("\n[3] Colores de pantalla completa (mira que no queden franjas ni puntos):");
  tft.fillScreen(ILI9341_RED);   pausa("rojo", 800);
  tft.fillScreen(ILI9341_GREEN); pausa("verde", 800);
  tft.fillScreen(ILI9341_BLUE);  pausa("azul", 800);
  tft.fillScreen(ILI9341_WHITE); pausa("blanco", 800);
  tft.fillScreen(ILI9341_BLACK); pausa("negro", 800);

  Serial.println("\n[4] Marco y rejilla (se deben ver los 4 bordes rojos completos):");
  tft.fillScreen(ILI9341_BLACK);
  for (int x = 0; x < 320; x += 40) tft.drawFastVLine(x, 0, 240, ILI9341_DARKGREY);
  for (int y = 0; y < 240; y += 40) tft.drawFastHLine(0, y, 320, ILI9341_DARKGREY);
  tft.drawRect(0, 0, 320, 240, ILI9341_RED);
  tft.drawRect(1, 1, 318, 238, ILI9341_RED);

  Serial.println("\n[5] Orientacion: con la tira a la IZQUIERDA, 'ARRIBA' debe leerse arriba y derecho.");
  tft.setTextColor(ILI9341_YELLOW, ILI9341_BLACK);
  tft.setTextSize(3);
  tft.setCursor(110, 12);  tft.print("ARRIBA");
  tft.fillTriangle(160, 50, 145, 70, 175, 70, ILI9341_YELLOW);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(20, 110);  tft.print("KIDBOX - prueba pantalla");
  tft.setCursor(20, 140);  tft.print("ILI9341 320x240");
  delay(2500);

  Serial.println("\n[6] Brillo por PWM en GP26 (debe bajar y volver a subir):");
  for (int b = 255; b >= 10; b -= 5) { analogWrite(TFT_LED, b); delay(15); }
  delay(400);
  for (int b = 10; b <= 255; b += 5) { analogWrite(TFT_LED, b); delay(15); }
  Serial.println("   listo");
}

void pantallaEstado() {
  tft.fillScreen(ILI9341_BLACK);
  tft.drawRect(0, 0, 320, 240, ILI9341_RED);
  tft.setTextColor(ILI9341_YELLOW);
  tft.setTextSize(3);
  tft.setCursor(20, 20);  tft.print("PANTALLA OK?");
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(20, 70);
  tft.print(fallas == 0 ? "Checks [1][2]: OK" : "Checks [1][2]: FALLA");
  tft.setCursor(20, 100); tft.print("Temperatura del chip:");
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 8000) {                 // espera el Monitor Serie
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); delay(100);
  }

  Serial.println("\n==== KIDBOX - PRUEBA DE PANTALLA ====");
  tInicial = tMax = temperatura();
  Serial.print("Temperatura inicial: "); Serial.print(tInicial, 1); Serial.println(" C");

  fallas = checkCortoGND() + checkPuentes();
  if (fallas) {
    Serial.print("\nRESULTADO CHECKS: "); Serial.print(fallas);
    Serial.println(" falla(s). Revisa cables antes de seguir. (Igual intento encender la pantalla.)");
  } else {
    Serial.println("\nRESULTADO CHECKS: OK.");
  }

  pinMode(TFT_LED, OUTPUT);
  analogWrite(TFT_LED, 255);
  SPI.setTX(TFT_MOSI);
  SPI.setSCK(TFT_SCK);
  SPI.setRX(4);                 // MISO no se usa; GP4 evita que tome un pin de botón
  SPI.begin();
  tft.begin();
  tft.setRotation(3);           // tira (J3) a la izquierda, como en la PCB

  pruebaVisual();
  pantallaEstado();
  Serial.println("\nAhora temperatura cada 2 s (2 minutos). Revisa tambien al tacto:\n");
}

void loop() {
  static unsigned long tPrev = 0;
  if (millis() - tPrev < 2000) return;
  tPrev = millis();

  float t = temperatura();
  if (t > tMax) tMax = t;
  bool alerta = (t - tInicial > 8) || (t > 50);

  Serial.print("T = "); Serial.print(t, 1);
  Serial.print(" C   (inicio "); Serial.print(tInicial, 1);
  Serial.print(", max "); Serial.print(tMax, 1); Serial.print(")");
  if (alerta) Serial.print("   <<< SUBE DEMASIADO: desconecta el USB");
  Serial.println();

  tft.fillRect(20, 125, 290, 60, ILI9341_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(alerta ? ILI9341_RED : ILI9341_GREEN);
  tft.setCursor(20, 130); tft.print(t, 1); tft.print(" C");
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(20, 165); tft.print("inicio "); tft.print(tInicial, 1);
  tft.print("  max "); tft.print(tMax, 1);
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));   // latido
}
