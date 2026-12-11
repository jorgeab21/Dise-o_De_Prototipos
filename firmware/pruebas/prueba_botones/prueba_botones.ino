// =====================================================================
// KIDBOX - Prueba de BOTONES (PCB nueva, solo RP2350-Plus + 8 botones)
// Sin pantalla, sin DAC, sin SW10 (3V3_EN queda al aire = siempre ON).
// Placa: Generic RP2350 (core Philhower). Abrir Monitor Serie a 115200.
//
// Qué hace:
//  1) Al encender revisa si algún botón ya se lee APRETADO (corto a GND).
//  2) Revisa PUENTES entre pistas de botones (ej. GP16 con GP17).
//  3) Luego, cada vez que aprietas un botón: lo nombra por Serial y
//     parpadea el LED del módulo. Al probar los 8 avisa "TODOS OK".
//  4) Muestra la temperatura del chip al inicio y cada 5 s.
// =====================================================================

const int N = 8;
const int   PIN[N] = {18, 16, 17, 19, 12, 13, 14, 15};
const char* NOM[N] = {"UP (GP18)", "DOWN (GP16)", "LEFT (GP17)", "RIGHT (GP19)",
                      "SELECT (GP12)", "START (GP13)", "B (GP14)", "A (GP15)"};

bool estado[N];     // true = apretado (estable)
bool probado[N];
unsigned long tCambio[N];
int probados = 0;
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

void parpadeo(int veces, int ms) {
  for (int k = 0; k < veces; k++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(ms);
    digitalWrite(LED_BUILTIN, LOW);  delay(ms);
  }
}

// --- 1) Botones que ya se leen apretados al encender ---
int revisarPegados() {
  int malos = 0;
  Serial.println("\n[1] Botones apretados al encender (NO toques nada):");
  delay(200);
  for (int i = 0; i < N; i++) {
    if (digitalRead(PIN[i]) == LOW) {
      Serial.print("   OJO: "); Serial.print(NOM[i]);
      Serial.println(" se lee APRETADO -> posible corto a GND / puente / boton girado");
      malos++;
    }
  }
  if (malos == 0) Serial.println("   OK, ninguno pegado.");
  return malos;
}

// --- 2) Puentes entre pistas de botones ---
// Pone UN pin en LOW (nunca HIGH, así apretar un botón no hace corto)
// y mira si algún otro pin también baja.
int revisarPuentes() {
  int malos = 0;
  Serial.println("\n[2] Puentes entre pistas de botones (NO toques nada):");
  for (int i = 0; i < N; i++) {
    pinMode(PIN[i], OUTPUT);
    digitalWrite(PIN[i], LOW);
    delayMicroseconds(200);
    for (int j = 0; j < N; j++) {
      if (j != i && digitalRead(PIN[j]) == LOW) {
        Serial.print("   OJO: puente entre "); Serial.print(NOM[i]);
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
  for (int i = 0; i < N; i++) pinMode(PIN[i], INPUT_PULLUP);

  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 5000) parpadeo(1, 100);  // espera el Monitor Serie (max 5 s)

  Serial.println("\n==== KIDBOX - PRUEBA DE BOTONES ====");
  tInicial = tMax = temperatura();
  Serial.print("Temperatura inicial: "); Serial.print(tInicial, 1); Serial.println(" C");
  int problemas = revisarPegados() + revisarPuentes();

  for (int i = 0; i < N; i++) {
    estado[i] = (digitalRead(PIN[i]) == LOW);
    probado[i] = false;
    tCambio[i] = 0;
  }

  if (problemas == 0) {
    Serial.println("\nAutochequeo OK. Aprieta cada boton (8 en total).");
    parpadeo(3, 150);
  } else {
    Serial.print("\nAutochequeo con "); Serial.print(problemas);
    Serial.println(" problema(s). Revisa soldaduras antes de seguir.");
    parpadeo(10, 60);
  }
}

void loop() {
  unsigned long ahora = millis();

  for (int i = 0; i < N; i++) {
    bool lectura = (digitalRead(PIN[i]) == LOW);
    if (lectura != estado[i] && ahora - tCambio[i] > 30) {   // antirrebote 30 ms
      estado[i] = lectura;
      tCambio[i] = ahora;

      if (lectura) {
        Serial.print("Apretado: "); Serial.println(NOM[i]);
        digitalWrite(LED_BUILTIN, HIGH);
        if (!probado[i]) {
          probado[i] = true;
          probados++;
          Serial.print("   -> probados "); Serial.print(probados); Serial.println("/8");
          if (probados == N) Serial.println("\n*** TODOS LOS BOTONES OK ***\n");
        }
      } else {
        digitalWrite(LED_BUILTIN, LOW);
      }
    }
  }

  // Cada 10 s recuerda cuáles faltan
  static unsigned long tAviso = 0;
  if (probados < N && ahora - tAviso > 10000) {
    tAviso = ahora;
    Serial.print("Faltan: ");
    for (int i = 0; i < N; i++) if (!probado[i]) { Serial.print(NOM[i]); Serial.print("  "); }
    Serial.println();
  }

  // Cada 5 s muestra la temperatura del chip
  static unsigned long tTemp = 0;
  if (ahora - tTemp >= 5000) {
    tTemp = ahora;
    imprimirTemp();
  }
}
