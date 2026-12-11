# Firmware KIDBOX: archivo de pines y pruebas de la placa

> **El firmware de la consola (menú, juegos, límite de sesión) está en [`../Firmware_KIDBOX/`](../Firmware_KIDBOX/)** y se carga con PlatformIO; ver *Cómo reproducirlo* en el [README principal](../README.md#cómo-reproducirlo).
> Esta carpeta tiene el archivo de pines y los sketches para probar la placa por etapas (Arduino IDE + Adafruit ILI9341).

Responsable: **Jorge Becerra** (juego) · Pruebas de bring-up: Daniel Pizarro

## Cómo compilar y cargar las pruebas

1. **Arduino IDE 2.x** → *Preferencias* → URL adicional de tarjetas:
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
2. *Gestor de tarjetas* → instalar **Raspberry Pi Pico/RP2040/RP2350** (Earle Philhower), versión 6.3.0 o superior.
3. *Gestor de librerías* → instalar **Adafruit ILI9341** y **Adafruit GFX Library**. La librería `I2S` viene con el core.
4. Tarjeta: **Generic RP2350**. Puerto: el COM del módulo (no los de Bluetooth).
5. Abrir el `.ino`, subir y abrir el Monitor Serie a **115200**.

Si el puerto no aparece: mantener **BOOT**, conectar el USB y arrastrar el `.uf2` (*Sketch → Exportar binario compilado*) a la unidad `RP2350`.

Desde la terminal (opcional):

```
arduino-cli compile --fqbn rp2040:rp2040:generic_rp2350 firmware/pruebas/prueba_botones
arduino-cli upload  --fqbn rp2040:rp2040:generic_rp2350 -p COM5 firmware/pruebas/prueba_botones
```

## Archivo de pines

[`pines.h`](pines.h) es igual al esquemático de la PCB v1.0. Todo sketch debe usar estos nombres.

## Escalera de firmware (en la placa fabricada)

| Peldaño | Qué | Sketch | Probado en la PCB 2 |
| :-- | :-- | :-- | :-- |
| 1 | Blink | `pruebas/autotest_modulo` (LED de estado) | ✅ 20-nov |
| 2 | Log serie | `pruebas/autotest_modulo` | ✅ 20-nov |
| 3 | Botones | `pruebas/prueba_botones` | 🟡 6 de 8 (27-nov) |
| 4 | Pantalla | `pruebas/prueba_pantalla_check` | ☐ |
| 5 | Audio | `pruebas/prueba_dac_check` | ✅ 27-nov (suena) |
| 6 | **Lazo principal: el juego** | [`../Firmware_KIDBOX/`](../Firmware_KIDBOX/) | ✅ 7-dic (en la carcasa) |

## Pruebas de bring-up (`pruebas/`)

| Sketch | Qué revisa |
| :-- | :-- |
| `autotest_modulo` | Los 17 GPIO del diseño: pull-up, pull-down (evita la errata RP2350-E9) y puentes, más la temperatura del chip. Válido sin pantalla ni DAC y sin apretar botones. |
| `prueba_botones` | Botones pegados, puentes y el nombre de cada botón al apretarlo. |
| `prueba_pantalla_check` | Cortos y puentes en los pines del LCD, colores, marco, orientación, brillo PWM y temperatura. |
| `prueba_dac_check` | Cortos y puentes en I2S, canal izquierdo y derecho, volumen, escala y temperatura. |
| `prueba_kidbox_completa` | Las 5 etapas juntas (incluye `voces.h`). |

## Juego

El juego está en [`../Firmware_KIDBOX/`](../Firmware_KIDBOX/): 3 juegos (Notas Musicales, Memorice y Apple Worm), límite de sesión configurable en el Monitor de Sistema (`SELECT + B`) y suspensión (`SELECT + START`). Los controles están en el [README principal](../README.md#controles).

- [x] Video del producto funcionando: [videos/2026-12-07_jugando_en_carcasa.mp4](videos/2026-12-07_jugando_en_carcasa.mp4) (consola cerrada, jugando) y [videos/2026-12-07_menu_y_monitor_en_carcasa.mp4](videos/2026-12-07_menu_y_monitor_en_carcasa.mp4) (menú y monitor del sistema)

Notas para el juego:
- Al iniciar, llamar a `tft.begin()` y `tft.setRotation(3)`. Si ningún programa controla la pantalla, sus pines quedan flotando y se pone blanca.
- Volumen: el juego limita la amplitud a 3 % (≈ 983 de 32767, **−30 dBFS**, `SAFE_VOL_CAP` en `Firmware_KIDBOX/src/main.cpp`), con 6/10 (−35 dBFS) por defecto. Es el requisito de seguridad auditiva R8 de [DECISIONES.md](../DECISIONES.md). Los sketches de prueba no siguen este tope: usarlos con los audífonos fuera de los oídos.
- Usar audífonos estéreo **TRS** (2 rayas). Los TRRS mezclan los canales.
