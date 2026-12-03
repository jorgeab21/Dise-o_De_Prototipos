// =====================================================================
// KIDBOX - Archivo de pines (igual al esquemático de la PCB v1.0)
// Fuente: hardware/KIDBOX/KIDBOX.kicad_sch y hardware/scripts/kidbox_datos.py
// Placa: Waveshare RP2350-Plus, core Arduino-Pico (Earle Philhower),
//        tarjeta "Generic RP2350".
// Si cambia el esquemático, se cambia este archivo (y viceversa).
// =====================================================================
#pragma once

// ---- Pantalla TFT ILI9341 2.4" (J3, SPI0) ----
#define PIN_LCD_CS    0    // pin 1 del módulo
#define PIN_LCD_RST   1    // pin 2
#define PIN_LCD_DC    2    // pin 4
#define PIN_LCD_MOSI  3    // pin 5  (SPI0 TX)
#define PIN_LCD_SCK   6    // pin 9  (SPI0 SCK)
#define PIN_LCD_MISO  4    // NO conectado en la PCB; se asigna para que SPI no tome un pin de botón
#define PIN_LCD_LED  26    // pin 31 (brillo por PWM)
#define LCD_ROTACION  3    // tft.setRotation(3): tira J3 a la izquierda

// ---- Botones (pull-up interno, apretado = LOW) ----
#define PIN_BTN_SELECT 12  // pin 16
#define PIN_BTN_START  13  // pin 17
#define PIN_BTN_B      14  // pin 19
#define PIN_BTN_A      15  // pin 20
#define PIN_BTN_DOWN   16  // pin 21
#define PIN_BTN_LEFT   17  // pin 22
#define PIN_BTN_UP     18  // pin 24
#define PIN_BTN_RIGHT  19  // pin 25

// ---- Audio I2S -> DAC GY-PCM5102 (J5) ----
#define PIN_I2S_BCK   20   // pin 26
#define PIN_I2S_LCK   21   // pin 27 (debe ser BCK + 1, lo exige la librería I2S)
#define PIN_I2S_DIN   22   // pin 29

// ---- Alimentación (sin GPIO) ----
// 3V3 = pin 36 (TP1), GND = pin 38 (TP2).
// Pin 37 (3V3_EN) sin soldar: el módulo queda siempre encendido (ver hardware/CAMBIOS.md).

// Nota RP2350-E9: un pin con pull-down puede quedar pegado en alto.
// Los botones usan pull-up, así que no les afecta.
