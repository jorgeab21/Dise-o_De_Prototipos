// =====================================================================
// KIDBOX - PRUEBA DEL DAC con checks y temperatura (módulo + DAC GY-PCM5102)
// Placa: Generic RP2350 (core Philhower). Monitor Serie a 115200.
// Conexión (igual que la PCB): VIN=3V3 (pin 36), GND, BCK=GP20, LCK/RCK=GP21,
// DIN=GP22, SCK=GND. Puentes del DAC ya cerrados (XSMT en alto).
//
// Checks antes de iniciar el I2S:
//   [1] BCK, LCK y DIN sin corto a GND (con pull-up deben leer 1).
//   [2] Sin puentes entre esos 3 pines.
// Prueba de audio (tú confirmas escuchando, audífonos LEJOS del oído al inicio):
//   [3] Tono solo en el canal IZQUIERDO.
//   [4] Tono solo en el canal DERECHO.
//   [5] Volumen bajo -> medio -> alto (tope de seguridad 16000).
//   [6] Escala DO-RE-MI-FA-SOL en ambos canales.
// Después: repite el ciclo cada 15 s y muestra la temperatura cada 2 s.
// =====================================================================
#include <I2S.h>

const int BCK = 20, LCK = 21, DIN = 22;           // LCK = BCK + 1 (lo exige arduino-pico)
const int N = 3;
const int   PIN[N] = {BCK, LCK, DIN};
const char* NOM[N] = {"GP20 BCK", "GP21 LCK/RCK", "GP22 DIN"};
const int RATE = 44100;

I2S i2s(OUTPUT);
float tInicial = 0, tMax = 0;
int fallas = 0;

float temperatura() {
  float s = 0;
  for (int k = 0; k < 8; k++) s += analogReadTemp();
  return s / 8.0;
}

int checkCortoGND() {
  int malos = 0;
  Serial.println("\n[1] Pines I2S con pull-up (debe leer 1):");
  for (int i = 0; i < N; i++) pinMode(PIN[i], INPUT_PULLUP);
  delay(5);
  for (int i = 0; i < N; i++) {
    if (digitalRead(PIN[i]) == LOW) {
      Serial.print("   FALLA: "); Serial.print(NOM[i]);
      Serial.println(" lee 0 -> corto a GND (cable/soldadura)");
      malos++;
    }
  }
  if (malos == 0) Serial.println("   OK, los 3 leen 1.");
  return malos;
}

int checkPuentes() {
  int malos = 0;
  Serial.println("\n[2] Puentes entre BCK, LCK y DIN:");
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

// Tono: ampL / ampR = volumen de cada canal (0 = silencio)
void tono(float f, int ms, int16_t ampL, int16_t ampR) {
  int n = RATE * ms / 1000;
  for (int i = 0; i < n; i++) {
    float s = sinf(2.0f * PI * f * i / RATE);
    i2s.write16((int16_t)(ampL * s), (int16_t)(ampR * s));
  }
}

void silencio(int ms) {
  int n = RATE * ms / 1000;
  for (int i = 0; i < n; i++) i2s.write16(0, 0);
}

void cicloAudio() {
  Serial.println("\n[3] Solo IZQUIERDO: tono GRAVE 300 Hz, 2 s");
  tono(300, 2000, 8000, 0);      silencio(600);
  Serial.println("[4] Solo DERECHO: tono AGUDO 1200 Hz, 2 s");
  tono(1200, 2000, 0, 8000);     silencio(600);
  Serial.println("[3b] Alternado: grave IZQ / agudo DER, 4 veces");
  for (int k = 0; k < 4; k++) { tono(300, 400, 8000, 0); tono(1200, 400, 0, 8000); }
  silencio(600);
  Serial.println("[5] Volumen BAJO / MEDIO / ALTO (ambos canales):");
  tono(523, 900, 2000, 2000);    silencio(250);
  tono(523, 900, 6000, 6000);    silencio(250);
  tono(523, 900, 16000, 16000);  silencio(500);
  Serial.println("[6] Escala DO-RE-MI-FA-SOL:");
  const float nota[5] = {523.25, 587.33, 659.25, 698.46, 783.99};
  for (int k = 0; k < 5; k++) { tono(nota[k], 300, 6000, 6000); silencio(60); }
  silencio(300);
  Serial.println("   fin del ciclo de audio");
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

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 8000) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); delay(100);
  }

  Serial.println("\n==== KIDBOX - PRUEBA DEL DAC ====");
  Serial.println("Audifonos LEJOS del oido al principio; acercalos de a poco.");
  tInicial = tMax = temperatura();
  Serial.print("Temperatura inicial: "); Serial.print(tInicial, 1); Serial.println(" C");

  fallas = checkCortoGND() + checkPuentes();
  if (fallas) {
    Serial.print("\nRESULTADO CHECKS: "); Serial.print(fallas);
    Serial.println(" falla(s). Revisa cables antes de seguir.");
    while (true) { digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); delay(60); }
  }
  Serial.println("\nRESULTADO CHECKS: OK.");

  i2s.setBCLK(BCK);
  i2s.setDATA(DIN);
  i2s.setBitsPerSample(16);
  if (!i2s.begin(RATE)) {
    Serial.println("ERROR: no se pudo iniciar el I2S");
    while (true) { digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); delay(60); }
  }
  Serial.println("I2S iniciado.");
  cicloAudio();
}

void loop() {
  static unsigned long tTemp = 0, tAudio = millis();
  if (millis() - tTemp >= 2000) { tTemp = millis(); imprimirTemp(); digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); }
  if (millis() - tAudio >= 15000) { tAudio = millis(); cicloAudio(); }
  silencio(20);                      // mantiene el I2S alimentado con ceros entre ciclos
}
