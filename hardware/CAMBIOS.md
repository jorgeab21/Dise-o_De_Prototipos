# CAMBIOS.md — Diferencias entre la PCB v1.0 (diseño) y la placa armada

Todo cable volante, componente cambiado o pieza que no se montó según el diseño queda anotado aquí.
El diseño de referencia es `hardware/KIDBOX/` (v1.0, enviado a fabricar el 28-oct-2026).

| # | Fecha | Qué cambió | Por qué | Efecto | Placa |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 1 | 16-nov-2026 | **SW10 (interruptor ON/OFF) eliminado.** El pin 37 del módulo (3V3_EN) queda sin soldar. | Seguridad eléctrica: en los dos primeros intentos hubo problemas de corriente (el módulo de la placa 1 se quemó) y no quisimos arriesgar que volviera a pasar con un componente más en la línea de alimentación. También lo recomendó el profesor. | Con su pull-up interno, el módulo queda **siempre encendido**: se enciende al conectar el USB-C y se apaga al desconectarlo. El firmware tiene un modo Suspender (apaga la pantalla). La ventana del switch en la carcasa queda sin uso. | Placa 2 |
| 2 | 20-nov-2026 | **RP2350-Plus soldado directo**, sin las tiras hembra J1/J2 del BOM. | Decisión del equipo al armar *(completar el motivo)*. | No se puede sacar el módulo sin desoldarlo. | Placa 2 |
| 3 | 20-nov-2026 | Del módulo se soldaron **solo los 26 pines usados**. Quedaron sin soldar los pines 6, 7, 10, 11, 12, 14, 15, 30, 32, 34, 35, 37, 39 y 40. | Menos riesgo de puentes. Ninguno de esos pines está conectado en la PCB (GP4, GP5, GP7–GP11, RUN, GP27, GP28, ADC_VREF, 3V3_EN, VSYS, VBUS). | Ninguno. | Placa 2 |
| 4 | 4-dic-2026 | **SELECT y START (SW5, SW6) con otro modelo de pulsador**, de color rojo/vino *(completar modelo y medida)*. El 27-nov estaban sin montar. | No quedaban pulsadores del modelo usado en los otros 6 botones. | Calzan en la misma huella y funcionan: `prueba_botones` dio los 8 OK el 4-dic. Se distinguen por color del resto de los botones. | Placa 2 |
| 5 | 11-dic-2026 *(registro)* | **C2 y C3 (cerámicos 100 nF) y C4 (electrolítico 10 µF) no montados.** | Eran condensadores de desacople para bajar el ruido en la alimentación de la pantalla y el DAC. La pantalla, el DAC y el RP2350-Plus son módulos que ya traen su propio desacople, y en las pruebas no se observó ruido: la imagen sale sin parpadeos ni artefactos, el audio sin zumbido y los botones responden sin retraso. | Ninguno observado. Su aporte sería mínimo en este prototipo; las huellas quedan libres por si hicieran falta. No se midió el ruido con osciloscopio. | Placa 2 |
| 6 | 11-dic-2026 *(registro)* | **Sin batería: la consola se alimenta por el USB-C del módulo.** | No se consiguió un adaptador entre el conector de la batería LiPo 103450 del profesor (blanco, parece PH2.0) y el conector BAT del RP2350-Plus, así que no se pudo conectar. | La consola funciona solo enchufada (cargador USB o power bank). No se pudo medir la autonomía ni hacer las pruebas con batería de la etapa 7. El bolsillo de la batería en la carcasa queda sin uso. | Placa 2 |

## Placa 1 (descartada)

El módulo RP2350-Plus de la placa 1 se dañó el 13-nov-2026: la zona del USB-C y el pin 40 se calentaban incluso apagado.
Lo más probable es un daño interno del módulo. Los pines 39 (VSYS) y 40 (VBUS) no están conectados en la PCB.
Esa experiencia dio origen al armado por etapas de la placa 2 ([bringup/REGISTRO_ARMADO_PCB2.md](bringup/REGISTRO_ARMADO_PCB2.md)).
