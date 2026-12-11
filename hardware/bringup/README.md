# Bring-up de la PCB 2

La placa se armó por etapas: **soldar → probar**, sin avanzar si una prueba falla. El registro completo, etapa por etapa, está en [REGISTRO_ARMADO_PCB2.md](REGISTRO_ARMADO_PCB2.md).

## Resumen de mediciones

| Medición | Dónde | Valor | Fecha |
| :-- | :-- | :-- | :-- |
| TP1 ↔ TP2 sin energía | Continuidad | No pita (sin corto) | 20-nov |
| 3V3 con el módulo solo | Pin 36 ↔ GND | 3.26 V | 20-nov |
| 3V3 con el módulo soldado | TP1 ↔ TP2 | 3.28 V | 20-nov |
| 5V (VBUS por USB) | *(no hay punto de prueba: medir en el pad VBUS del módulo con cuidado o con un medidor USB)* | __ V | |
| Consumo en reposo | Corriente por USB o batería | __ mA | |
| Consumo jugando (pantalla + audio) | | __ mA | |
| Temperatura del chip, módulo solo | `autotest_modulo` | 21.6 → 23.3 °C (+1.7) | 20-nov |
| 1 hora encendido, todo junto | Sin reinicios | ☐ | |
| 5 minutos en mesa, sin reinicios | | ☐ | |

## Checklist (Semana 11)

| # | Paso | Estado |
| :-- | :-- | :-- |
| 1 | Inspección visual con lupa | ✅ Etapa 0 |
| 2 | Continuidad sin energía: riel a GND | ✅ Etapas 0 y 3 |
| 3 | Energizar sin módulos | ✅ Etapa 1 (módulo solo por USB) |
| 4 | Microcontrolador y blink | ✅ Etapa 3 (`autotest_modulo`) |
| 5 | Un periférico a la vez | 🟡 DAC ✅, botones 6/8, pantalla ☐ |
| 6 | Todo junto, una hora encendido | ☐ |

## Evidencia por subir

- [ ] `fotos/` con fotos macro de las soldaduras (frente y reverso)
- [x] Foto con TP1 y TP2 marcados: [fotos/2026-12-10_tp1_tp2_marcados.jpg](fotos/2026-12-10_tp1_tp2_marcados.jpg)
- [ ] `log_primer_arranque.txt`: salida del Monitor Serie de `autotest_modulo` en la PCB 2
- [ ] Consumo en reposo y jugando
