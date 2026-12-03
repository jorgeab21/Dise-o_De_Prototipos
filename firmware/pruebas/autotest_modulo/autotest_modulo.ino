// =====================================================================
// KIDBOX - AUTOTEST DEL MODULO RP2350-Plus (pines del diseño + temperatura)
// Placa: Generic RP2350 (core Philhower). Abrir Monitor Serie a 115200.
//
// Cuándo usarlo:
//   Etapa 1: módulo nuevo SOLO, conectado por USB (nada soldado).
//   Etapa 3: módulo ya soldado a la PCB 2, con C2-C4, SIN botones,
//            SIN pantalla y SIN DAC (ellos cambian las lecturas).
//
// Qué revisa en los 17 pines que usa la PCB:
//   [1] Resistencia interna hacia ARRIBA -> el pin debe leer 1.
//       Si lee 0: el pin está en corto a GND o dañado.
//   [2] Resistencia interna hacia ABAJO -> el pin debe leer 0.
//       Si lee 1: el pin está en corto a 3V3 o dañado.
//       (Antes se lleva el pin a 0 un instante: evita la falla RP2350-E9,
//        que puede dejar el pin "pegado" en alto y dar un falso error.)
//   [3] Puentes entre pines: lleva UN pin a 0 y revisa que los demás
//       sigan en 1 (nunca saca 1 a la fuerza, así no hace cortos).
//   [4] Temperatura interna cada 2 s. Avisa si sube mucho sin carga.
//
// LED del módulo: 3 parpadeos lentos = todo OK, parpadeo rápido = falla.
// =====================================================================

const int N = 17;
const int   PIN[N] = {0, 1, 2, 3, 6, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 26};
const char* NOM[N] = {"GP0  LCD_CS",  "GP1  LCD_RST", "GP2  LCD_DC",  "GP3  LCD_MOSI",
                      "GP6  LCD_SCK", "GP12 SELECT",  "GP13 START",   "GP14 B",
                      "GP15 A",       "GP16 DOWN",    "GP17 LEFT",    "GP18 UP",
                      "GP19 RIGHT",   "GP20 I2S_BCK", "GP21 I2S_LCK", "GP22 I2S_DIN",
                      "GP26 LCD_LED"};

float tInicial = 0;

void parpadeo(int veces, int ms) {
  for (int k = 0; k < veces; k++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(ms);
    digitalWrite(LED_BUILTIN, LOW);  delay(ms);
  }
}

float temperatura() {
  float s = 0;
  for (int k = 0; k < 8; k++) s += analogReadTemp();   // promedio de 8 lecturas
  return s / 8.0;
}

// [1] Pull-up: todos deben leer 1
int pruebaArriba() {
  int malos = 0;
  Serial.println("\n[1] Resistencia hacia ARRIBA (debe leer 1):");
  for (int i = 0; i < N; i++) pinMode(PIN[i], INPUT_PULLUP);
  delay(5);
  for (int i = 0; i < N; i++) {
    if (digitalRead(PIN[i]) == LOW) {
      Serial.print("   FALLA: "); Serial.print(NOM[i]);
      Serial.println(" lee 0 -> corto a GND o pin dañado");
      malos++;
    }
  }
  if (malos == 0) Serial.println("   OK, los 17 leen 1.");
  return malos;
}

// [2] Pull-down: todos deben leer 0
int pruebaAbajo() {
  int malos = 0;
  Serial.println("\n[2] Resistencia hacia ABAJO (debe leer 0):");
  for (int i = 0; i < N; i++) {
    pinMode(PIN[i], OUTPUT);
    digitalWrite(PIN[i], LOW);          // lo baja un instante (evita RP2350-E9)
    delayMicroseconds(50);
    pinMode(PIN[i], INPUT_PULLDOWN);
    delay(2);
    if (digitalRead(PIN[i]) == HIGH) {
      Serial.print("   FALLA: "); Serial.print(NOM[i]);
      Serial.println(" lee 1 -> corto a 3V3 o pin dañado");
      malos++;
    }
    pinMode(PIN[i], INPUT_PULLUP);
  }
  if (malos == 0) Serial.println("   OK, los 17 leen 0.");
  return malos;
}

// [3] Puentes entre pines
int pruebaPuentes() {
  int malos = 0;
  Serial.println("\n[3] Puentes entre pines:");
  for (int i = 0; i < N; i++) pinMode(PIN[i], INPUT_PULLUP);
  delay(5);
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

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 8000) parpadeo(1, 100);   // espera el Monitor Serie

  Serial.println("\n==== KIDBOX - AUTOTEST DEL MODULO ====");
  Serial.println("No toques la placa durante la prueba.");
  tInicial = temperatura();
  Serial.print("Temperatura inicial: "); Serial.print(tInicial, 1); Serial.println(" C");

  int fallas = pruebaArriba() + pruebaAbajo() + pruebaPuentes();

  Serial.println("\n-------------------------------------");
  if (fallas == 0) {
    Serial.println("RESULTADO: OK, los 17 pines del diseño responden bien.");
    parpadeo(3, 400);
  } else {
    Serial.print("RESULTADO: "); Serial.print(fallas);
    Serial.println(" falla(s). Anótalas y NO sigas soldando.");
  }
  Serial.println("Ahora mide la temperatura durante 2 minutos (cada 2 s):\n");
  if (fallas) while (true) {                       // falla: queda avisando
    parpadeo(5, 60);
    Serial.print("T = "); Serial.print(temperatura(), 1); Serial.println(" C  (hubo fallas)");
    delay(1500);
  }
}

void loop() {
  static unsigned long tPrev = 0;
  static float tMax = 0;
  if (millis() - tPrev < 2000) return;
  tPrev = millis();

  float t = temperatura();
  if (t > tMax) tMax = t;
  Serial.print("T = "); Serial.print(t, 1);
  Serial.print(" C   (inicio "); Serial.print(tInicial, 1);
  Serial.print(", max "); Serial.print(tMax, 1); Serial.print(")");
  if (t - tInicial > 8 || t > 50) Serial.print("   <<< SUBE DEMASIADO: desconecta el USB");
  Serial.println();
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));   // latido: el programa sigue vivo
}
