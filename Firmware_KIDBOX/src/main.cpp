#include <Arduino.h>
#include <TFT_eSPI.h>
#include <I2S.h>

// --- PINES DE HARDWARE (Según ESPECIFICACION.md v1.0) ---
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

// --- INSTANCIAS ---
TFT_eSPI tft = TFT_eSPI();
I2S i2s(OUTPUT);

// --- VARIABLES GLOBALES ---
enum Estado { MENU, JUEGO_1 };
Estado estadoActual = MENU;

int opcionSeleccionada = 0;
bool dibujado = false; // Control para no parpadear la pantalla

// Variables del Juego 1 (Cubo móvil)
int jugadorX = 160;
int jugadorY = 120;

// --- FUNCIONES DE AUDIO ---
void playTone(int freq, int duration_ms) {
  int samples = (44100 * duration_ms) / 1000;
  int half_period = 44100 / freq / 2;
  int32_t sample_val = 5000; // Volumen moderado para probar con audífonos
  
  for (int i = 0; i < samples; i++) {
    if ((i / half_period) % 2 == 0) {
      i2s.write(sample_val); i2s.write(sample_val);
    } else {
      i2s.write(-sample_val); i2s.write(-sample_val);
    }
  }
}

// --- LECTURA DE BOTONES CON ANTIRREBOTE BÁSICO ---
bool isPressed(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(150); // Antirrebote rústico
    return true;
  }
  return false;
}

void setup() {
  // 1. Configurar botones con Pull-Up interno
  int botones[] = {BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_SELECT, BTN_START};
  for (int i = 0; i < 8; i++) {
    pinMode(botones[i], INPUT_PULLUP);
  }

  // 2. Inicializar Pantalla
  pinMode(TFT_BL_PIN, OUTPUT);
  analogWrite(TFT_BL_PIN, 180); // Brillo inicial
  
  tft.init();
  tft.setRotation(3); // Orientación horizontal
  
  // 3. Inicializar Audio (DAC I2S)
  i2s.setBCLK(I2S_BCLK);
  i2s.setDATA(I2S_DOUT);
  i2s.setBitsPerSample(16);
  i2s.begin(44100);

  // Sonido de inicio (Boot)
  playTone(880, 100);
  playTone(1760, 150);
}

// --- LÓGICA DEL MENÚ ---
void loopMenu() {
  if (!dibujado) {
    tft.fillScreen(TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(3);
    tft.setCursor(100, 30);
    tft.print("KIDBOX");
    
    tft.setTextSize(2);
    String opciones[3] = {"1. Cubo Loco", "2. Juego 2", "3. Juego 3"};
    
    for (int i = 0; i < 3; i++) {
      if (i == opcionSeleccionada) {
        tft.setTextColor(TFT_YELLOW);
        tft.print("-> ");
      } else {
        tft.setTextColor(TFT_WHITE);
        tft.print("   ");
      }
      tft.setCursor(60, 90 + (i * 35));
      tft.println(opciones[i]);
    }
    dibujado = true;
  }

  // Navegación
  if (isPressed(BTN_DOWN)) {
    opcionSeleccionada = (opcionSeleccionada + 1) % 3;
    playTone(600, 50); // Bip de interfaz
    dibujado = false;
  }
  if (isPressed(BTN_UP)) {
    opcionSeleccionada = (opcionSeleccionada + 2) % 3;
    playTone(600, 50);
    dibujado = false;
  }
  if (isPressed(BTN_A)) {
    playTone(1200, 100); // Sonido de confirmación
    if (opcionSeleccionada == 0) {
      estadoActual = JUEGO_1;
      jugadorX = 160; jugadorY = 120; // Resetear posición
      tft.fillScreen(TFT_BLACK);
    }
    dibujado = false;
  }
}

// --- LÓGICA JUEGO 1 ---
void loopJuego1() {
  // Borrar posición anterior dibujando un cuadrado negro encima
  tft.fillRect(jugadorX, jugadorY, 20, 20, TFT_BLACK);

  // Mover jugador leyendo pines directamente para mayor fluidez
  if (digitalRead(BTN_UP) == LOW)    jugadorY -= 3;
  if (digitalRead(BTN_DOWN) == LOW)  jugadorY += 3;
  if (digitalRead(BTN_LEFT) == LOW)  jugadorX -= 3;
  if (digitalRead(BTN_RIGHT) == LOW) jugadorX += 3;

  // Límites de pantalla (Resolución ILI9341 es 320x240)
  if (jugadorX < 0) jugadorX = 0;
  if (jugadorX > 300) jugadorX = 300;
  if (jugadorY < 0) jugadorY = 0;
  if (jugadorY > 220) jugadorY = 220;