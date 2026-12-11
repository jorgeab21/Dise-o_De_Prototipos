#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

void doomEnter(TFT_eSPI* tftPtr, uint8_t upPin, uint8_t downPin, uint8_t leftPin,
               uint8_t rightPin, uint8_t aPin, uint8_t bPin, uint8_t selPin, uint8_t startPin);

void doomExit();

// Retorna true mientras el juego sigue activo; false si el usuario eligio salir al menu KIDBOX
bool doomTick();