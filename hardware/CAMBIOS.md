# CAMBIOS.md — Diferencias entre la PCB v1.0 (diseño) y la placa armada

Todo cable volante, componente cambiado o pieza que no se montó según el diseño queda anotado aquí.
El diseño de referencia es `hardware/KIDBOX/` (v1.0, enviado a fabricar el 28-oct-2026).

| # | Fecha | Qué cambió | Por qué | Efecto | Placa |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 1 | 16-nov-2026 | **SW10 (interruptor ON/OFF) eliminado.** El pin 37 del módulo (3V3_EN) queda sin soldar. | Recomendación del profesor después de que se quemara el módulo de la placa 1. | Con su pull-up interno, el módulo queda **siempre encendido**. Se apaga desconectando la batería. | Placa 2 |
| 2 | 20-nov-2026 | **RP2350-Plus soldado directo**, sin las tiras hembra J1/J2 del BOM. | Decisión del equipo al armar *(completar el motivo)*. | No se puede sacar el módulo sin desoldarlo. | Placa 2 |
| 3 | 20-nov-2026 | Del módulo se soldaron **solo los 26 pines usados**. Quedaron sin soldar los pines 6, 7, 10, 11, 12, 14, 15, 30, 32, 34, 35, 37, 39 y 40. | Menos riesgo de puentes. Ninguno de esos pines está conectado en la PCB (GP4, GP5, GP7–GP11, RUN, GP27, GP28, ADC_VREF, 3V3_EN, VSYS, VBUS). | Ninguno. | Placa 2 |
| 4 | 27-nov-2026 | SELECT y START (SW5, SW6) no montados. | Faltaron pulsadores. | Las pistas se prueban puenteando la huella. | Placa 2 (pendiente) |
| 5 | ____ | ____ | ____ | ____ | ____ |

## Placa 1 (descartada)

El módulo RP2350-Plus de la placa 1 se dañó el 13-nov-2026: la zona del USB-C y el pin 40 se calentaban incluso apagado.
Lo más probable es un daño interno del módulo. Los pines 39 (VSYS) y 40 (VBUS) no están conectados en la PCB.
Esa experiencia dio origen al armado por etapas de la placa 2 ([bringup/REGISTRO_ARMADO_PCB2.md](bringup/REGISTRO_ARMADO_PCB2.md)).
