# KIDBOX — Registro de armado PCB 2 (soldar → probar)

Fecha de inicio: ____  ·  Responsable: ____  ·  Módulo RP2350-Plus nuevo (n.º/marca si tiene): ____

Regla de oro: **no se avanza a la etapa siguiente si la prueba no da OK.** Si algo falla, se anota aquí
y se para. Fotos de cada etapa en `armado/fotos/etapaN_*.jpg` (antes y después de soldar).

## Reglas de seguridad (aprendidas de la placa 1, que quemó el módulo)

1. **USB y batería DESCONECTADOS siempre que se suelde.**
2. **Nunca medir con energía entre pines vecinos** del módulo (ej. pin 39 VSYS y pin 38 GND están lado a lado).
   Medir voltaje solo entre **TP1 (3V3) y TP2 (GND)**, que están separados.
3. Cautín: soldar rápido (2–3 s por pata), sin apoyar la punta sobre el módulo.
4. Tras cada soldadura: mirar con luz (o foto con zoom del celular) que no haya puentes de estaño.
5. Si algo **se calienta o huele**, desconectar el USB de inmediato y anotar.

Multímetro ANENG DM850 (rango manual; puntas: negra COM, roja VΩ). Un **"1" a la izquierda = abierto / fuera de rango**.
Continuidad: `▸|·)))` · Resistencia: `Ω 2k` (si marca "1", subir a `20k`) · Voltaje: `V⎓ 20`. Nunca mA, 10A, hFE ni V~.

---

## Etapa 0 — PCB 2 vacía (sin energía)

| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| Revisión visual: rayas, cobre levantado, restos en los agujeros | Nada raro | | x |
| Ω entre TP1 (3V3) y TP2 (GND) | **OL** (abierto) | |x |
| Continuidad TP2 (GND) ↔ agujero J2 pin 38 (GND) | Pita | | x |
| Continuidad TP1 (3V3) ↔ agujero J2 pin 36 (3V3) | Pita | | x |
| Continuidad agujero J1 pin 1 (GP0) ↔ agujero J3 pin 3 (CS) | Pita | | x |

Notas: ________________________________________________

> **Orden ajustado (18-nov): el módulo aún no llega.** Se hacen primero las etapas que no necesitan energía
> (2, 4a, 5a, 6a, solo con multímetro) y el módulo se suelda al final. Cuando llegue: etapa 1 (probarlo solo),
> etapa 3 (soldarlo) y después las pruebas con energía 4b, 5b, 6b y 7. El autotest de la etapa 3 sigue siendo
> válido con botones y tiras ya soldados, siempre que **no se aprieten botones** y **sin pantalla ni DAC enchufados**.

## Etapa 1 — Módulo nuevo SOLO (nada soldado, por USB)

1. Revisión visual del módulo (componentes sueltos, golpes): ☐
2. Conectar USB → cargar `Documents\Arduino\autotest_modulo` (Puerto COM, o BOOT + arrastrar .uf2).
3. Abrir Monitor Serie a 115200 y anotar.

| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| LED del módulo hace 3 parpadeos lentos | Sí | | ☐ |
| [1] Pull-up (17 pines) | "OK, los 17 leen 1" | OK (sin fallas: el programa llegó al registro de temperatura) | x |
| [2] Pull-down (17 pines) | "OK, los 17 leen 0" | OK | x |
| [3] Puentes | "OK, sin puentes" | OK | x |
| Temperatura inicial / máxima a los 2 min | Sube < 8 °C, < 50 °C | 21.6 / 23.3 °C (+1.7) | x |
| Tacto (dedo) zona USB-C y chip tras 2 min | Tibio como mucho | | ☐ |
| Voltaje pin 36 (3V3) ↔ pin 3 (GND, el del otro lado) | 3.2–3.4 V | 3.26 V | x |

Notas: 20-nov, módulo nuevo en protoboard. Etapa 1 aprobada.

## Etapa 2 — Condensadores C2, C3, C4 (sin energía)

Soldar C2, C3 (cerámicos, sin polaridad) y **C4 con + en el pad cuadrado** (patas abiertas apenas).

| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| Polaridad C4 (franja − lejos del pad cuadrado) | Correcta | | ☐ |
| TP1 ↔ TP2 en `Ω 2k` | El número sube y termina en "1" (se cargan los condensadores) | | ☐ |

Notas: **etapa no realizada.** C2, C3 y C4 no se montaron: los módulos traen su propio desacople y no se observó ruido. Ver [CAMBIOS.md](../CAMBIOS.md), cambio 5.

## Etapa 3 — Módulo RP2350-Plus soldado (sin pantalla ni DAC enchufados; no apretar botones)

**USB desconectado.** Soldar el módulo con USB-C hacia el borde superior. Revisar puentes entre pines con foto.

| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| Ω TP1 ↔ TP2 **antes** de enchufar | Cientos de Ω (placa 1: ~324 Ω). **Nunca ~0 Ω** | Continuidad no pita (sin corto); TP1↔pin 36 y TP2↔pin 38 pitan | x |
| Conectar USB: voltaje TP1 ↔ TP2 | 3.2–3.4 V | 3.28 V | x |
| `autotest_modulo` [1] [2] [3] | Los tres OK | OK | x |
| Temperatura inicial / máxima a los 2 min | Sube < 8 °C, < 50 °C | ___ / ___ °C | ☐ |
| Tacto zona USB-C tras 2 min | Tibio como mucho | | ☐ |

Notas: 20-nov. Soldados 26 pines (sin 6,7,10,11,12,14,15,30,32,34,35,37,39,40; 37 sin soldar = siempre ON). Etapa 3 aprobada.

## Etapa 4a — 8 botones (SW1–SW8), SIN módulo (solo multímetro)

**USB desconectado.** Soldar las 4 patas de cada botón (incluido LEFT: las 4, por resistencia mecánica).
Medir en `▸|·)))` entre **TP2 (GND)** y el **agujero de J1/J2** de cada botón (los agujeros siguen vacíos).
Número de pin del módulo, contado como en el módulo (pin 1 = GP0, junto al USB-C):

| Botón | Agujero (pin del módulo) | Suelto: no pita | Apretado: pita | OK |
| :--- | :--- | :--- | :--- | :--- |
| SELECT | J1 pin 16 (GP12) | | | ☐ |
| START | J1 pin 17 (GP13) | | | ☐ |
| B | J1 pin 19 (GP14) | | | ☐ |
| A | J1 pin 20 (GP15) | | | ☐ |
| DOWN | J2 pin 21 (GP16) | | | ☐ |
| LEFT | J2 pin 22 (GP17) | | | ☐ |
| UP | J2 pin 24 (GP18) | | | ☐ |
| RIGHT | J2 pin 25 (GP19) | | | ☐ |
| TP1 ↔ TP2 en `Ω 2k` | sigue en "1" (sin corto) | | | ☐ |

Notas: ________________________________________________

## Etapa 5a — J3 (tira 1×14, pantalla), SIN módulo

**USB desconectado.** Soldar J3 con poco estaño (3V3 pasa entre los pines 9 y 10).

| Prueba (`▸|·)))`) | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| J3.1 (VCC) ↔ TP1 | Pita | | ☐ |
| J3.2 (GND) ↔ TP2 | Pita | | ☐ |
| TP1 ↔ J3.9 y TP1 ↔ J3.10 | **No** pita | | ☐ |
| Cada pin de J3 con su vecino (1-2, 2-3 … 13-14) | Ninguno pita | | ☐ |
| TP1 ↔ TP2 en `Ω 2k` | Sigue en "1" | | ☐ |

Notas: ________________________________________________

## Etapa 6a — J5 (tira 1×6, DAC), SIN módulo

**USB desconectado.** Soldar J5 con poco estaño (LCK pasa cerca de sus pines). Orden: 1 VIN, 2 GND, 3 LCK, 4 DIN, 5 BCK, 6 SCK.

| Prueba (`▸|·)))`) | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| J5.1 (VIN) ↔ TP1 | Pita | | ☐ |
| J5.2 (GND) ↔ TP2 y J5.6 (SCK) ↔ TP2 | Pitan (SCK va a GND) | | ☐ |
| Vecinos 1-2, 2-3, 3-4, 4-5, 5-6 | Ninguno pita | | ☐ |
| TP1 ↔ TP2 en `Ω 2k` | Sigue en "1" | | ☐ |

Notas: ________________________________________________

## Etapas con energía (cuando el módulo ya esté soldado, etapa 3)

### 4b — Botones
| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| `prueba_botones` [1] pegados y [2] puentes | Ambos OK | OK (4-dic) | ✅ |
| Apretar los 8 | "TODOS LOS BOTONES OK" | OK (4-dic) | ✅ |

Notas 4b (27-nov): 6 de 8 soldados y OK (cruceta UP/DOWN/LEFT/RIGHT, A, B). LEFT (GP17), que falló en la placa 1, responde bien.
~~Pendiente: SELECT y START (faltan pulsadores).~~ 4-dic: los 8 soldados y OK.

### 5b — Pantalla (**USB desconectado al enchufarla**, VCC en el pin 1)
| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| USB → `prueba_kidbox_completa` | Colores, marco, texto derecho (`setRotation(3)`) | OK (4-dic) | ✅ |
| Brillo por PWM (GP26) | Cambia | OK (4-dic) | ✅ |
| Temperatura / tacto tras 2 min | Normal | 27 °C al final (4-dic) | ✅ |

### 6b — DAC (**USB desconectado al enchufarlo**, VIN abajo)
| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| USB → `prueba_kidbox_completa` | Audio izquierdo y derecho en audífonos | OK (4-dic) | ✅ |
| Volumen A/B | Sube y baja, con tope | OK (4-dic) | ✅ |


Notas 6b (27-nov): DAC soldado en la PCB 2, suena en ambos lados, checks [1][2] OK, sin puentes en G/R/G/L.
Los canales no se separaban con audífonos de **3 rayas (TRRS, con micrófono)**: el jack del DAC es de 3 contactos
y deja sin tierra a esos audífonos, así que izquierdo y derecho se mezclan. No es falla de la placa.
→ Usar audífonos estéreo de **2 rayas (TRS)**, o sacar el enchufe hasta el primer clic. Anotar en el README.
Actualización: esos audífonos **tampoco separan izquierda/derecha en el PC** → el problema es de los audífonos, no de la placa.
Pendiente: confirmar la separación de canales con otros audífonos estéreo.

## Etapa 7 — Prueba completa y batería

| Prueba | Esperado | Medido | OK |
| :--- | :--- | :--- | :--- |
| `prueba_kidbox_completa` las 5 etapas | Todo OK | OK (4-dic), 27 °C antes de desconectar | ✅ |
| Polaridad del cable de batería con el multímetro (V⎓, rojo en el cable rojo) | Positivo, ~3.7–4.2 V | | ☐ |
| Coincide con ⊕ / ⊖ marcados junto al conector BAT del módulo | Sí | | ☐ |
| Batería conectada, sin USB: enciende | Sí | | ☐ |
| Batería + USB: el módulo no se calienta tras 5 min | Tibio como mucho | | ☐ |

Notas (4-dic): por USB pasaron todas las pruebas (`prueba_botones` y `prueba_kidbox_completa`, ambas ahora muestran la temperatura del chip cada 5 s). Temperatura del chip antes de desconectar: **27 °C**, sin alertas. Las pruebas con batería (filas 2–5) no se hicieron: no se consiguió un adaptador para conectar la batería al módulo, así que la consola se alimenta por USB-C. Ver [CAMBIOS.md](../CAMBIOS.md), cambio 6.

---

## Si algo falla

Anotar: **etapa, qué se acababa de soldar, qué se midió, foto**, y detenerse. Lo último soldado es el primer sospechoso.
