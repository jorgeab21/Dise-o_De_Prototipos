# KIDBOX

**Consola portátil para niños de 6 a 10 años, sin internet, con juegos que ejercitan la atención y la tolerancia a la frustración, y con un límite de sesión incorporado.**

Proyecto semestral del curso **IND474 · Diseño y Prototipo para el Desarrollo de Productos Físicos** · Universidad Adolfo Ibáñez, Facultad de Ingeniería y Ciencias · 2026, segundo semestre · Profesor: Sebastián Duarte.

> **Estado (11-dic-2026):** Prototipo funcional ensamblado en carcasa impresa en 3D con PCB v1.0 fabricada (JLCPCB): pantalla TFT ILI9341 (320×240), audio I2S y los 8 botones operativos. Firmware Dual-Core completo ([`Firmware_KIDBOX/`](Firmware_KIDBOX/)) con 3 juegos cognitivos, limitador parental de tiempo, Monitor de Sistema navegable (`SELECT + B`), modo suspensión y *Easter egg* de DOOM. Validación piloto completada con 2 niños (6 y 8 años) y 1 apoderada.

---

## Carta de presentación

Somos un equipo de cuatro estudiantes de Ingeniería Civil Industrial e Informática de la UAI. Este repositorio reúne el trabajo de nuestro proyecto semestral: el diseño y prototipo de **KIDBOX**, un producto físico que nace de una pregunta simple: ¿qué le pueden pasar los padres a su hijo cuando hoy le pasan el celular o la tablet?

Partimos del problema y no de la tecnología. Revisamos estudios sobre el uso de pantallas en la infancia, sobre por qué los padres las entregan y sobre qué tipo de juegos pueden aportar al desarrollo cognitivo. De ahí salió un concepto: una consola cerrada, sin internet ni tienda de aplicaciones, con pocos juegos elegidos por su objetivo y con un límite de tiempo que pone la propia consola, no el adulto.

A lo largo del semestre llevamos ese concepto a un prototipo funcional que integra electrónica (PCB propia), programación (firmware Dual-Core y juegos) y diseño mecánico (carcasa impresa en 3D), validándolo con niños y padres reales. Aquí documentamos cada etapa: lo que investigamos, lo que decidimos y por qué.

## Equipo

| Integrante | GitHub |
| :-- | :-- |
| Jorge Becerra | [jorgeab21](https://github.com/jorgeab21) |
| Benjamín Fernández | [benjafer38](https://github.com/benjafer38) |
| Adrián Medina | — |
| Daniel Pizarro | [DanielPizarroJ](https://github.com/DanielPizarroJ) |

---

## Problemas identificados

### 1. El problema de las familias

Los padres entregan el celular o la tablet para ocupar o calmar al niño, se sienten culpables al hacerlo y después no pueden limitar su uso sin conflicto.

| Dato | Fuente |
| :-- | :-- |
| El tiempo de juego en niños de 0 a 8 años creció 65 % entre 2020 y 2024. Los de 0 a 8 años pasan 2 h 27 min diarias frente a pantallas. | Common Sense Media, 2025 |
| En Chile, la edad promedio de primer uso es 7,2 años y la del primer celular propio, 9,7 años. | ClaroVTR y Criteria, 2025 |
| El 59,7 % de los cuidadores de niños de 0 a 6 años cree que lo ideal sería que no usaran dispositivos móviles, pero solo el 33,3 % de los niños no los usa en días sin jardín. | Centro UC de la Familia, 2025 |
| El 66 % de los padres usa pantallas para mantener ocupado al niño y el 25 % para calmarlo cuando está enojado. | Common Sense Media, 2025 |
| El 42 % de los padres siente que podría manejar mejor el tiempo de pantalla de sus hijos. | Pew Research Center, 2025 |

La exposición temprana se asocia con retrasos de comunicación y con más rabia y desregulación emocional (Takahashi 2023, Fitzpatrick 2024, Radesky 2022). Son estudios de asociación, no de causalidad. El detalle y las 16 referencias están en [KIDBOX.md](Documentacion/KIDBOX.md).

**Necesidad:** los padres necesitan que sus hijos se entretengan de forma autónoma por periodos cortos, sin contenido inapropiado ni diseños que capturan la atención, y sin tener que ser ellos quienes impongan el límite.

### 2. Usuario y cliente

- **Usuario:** niños y niñas de 6 a 10 años (palma de 76–95 mm de largo × 64–76 mm de ancho). Es la edad en que empieza el uso habitual de dispositivos y aún no llega el celular propio, correspondiendo a la etapa de operaciones concretas de Piaget. Validado en pruebas piloto con usuarios de 6 y 8 años.
- **Cliente:** madres, padres y cuidadores. Quien compra no es quien usa.

### 3. Desafíos técnicos resueltos en el desarrollo

- El parlante disponible en el DEC (CEET120B085) era de 12 V, por lo que se optó por salida de audio mediante DAC I2S con limitación de amplitud por firmware para proteger la audición infantil.
- La Waveshare RP2350-Plus trae cargador de batería LiPo por USB-C, pero en el prototipo la batería no se conectó porque no se consiguió el adaptador del conector ([CAMBIOS.md](hardware/CAMBIOS.md), cambio 6). La consola funciona por USB-C.
- La cruceta y botonera se implementaron con 8 tact switches THT y capuchones impresos en 3D sobre una PCB propia de 2 capas fabricada en JLCPCB.

El análisis preliminar está en [Ideación de Conceptos y factibilidad.pdf](Documentacion/Ideación%20de%20Conceptos%20y%20factibilidad.pdf).

---

## Nuestra propuesta

### Concepto

- **Dispositivo cerrado:** sin WiFi, sin Bluetooth abierto, sin tienda de aplicaciones, sin video ni publicidad.
- **Controles físicos** (cruceta de 4 direcciones + `A`, `B`, `SELECT`, `START`) en lugar de pantalla táctil, para evitar la lógica del scroll.
- **Biblioteca de 3 juegos cognitivos**, cada uno con un objetivo específico: memoria auditiva y ritmo, memoria visual y atención sostenida, y lógica espacial/planificación.
- **Limitador parental de sesión integrado:** configurable con aviso visual/sonoro y transición automática a modo suspensión (`Sleep`), delegando el límite a la consola y no al adulto.
- **Diseño que acompaña la frustración:** dificultad progresiva desbloqueable, sin penalización punitiva ni mecánicas adictivas de retención.

### Diferenciación

| Producto | Juego | Objetivo cognitivo o emocional | Sin internet abierto | Dispositivo propio |
| :-- | :-: | :-: | :-: | :-: |
| SoyMomo Reloj | No | No | Sí | Sí |
| SoyMomo Tablet Pro 2.0 | Sí, apps de terceros | Parcial | No | Sí |
| PleIQ | Sí | Sí | No | No |
| Tonies / Yoto | No, solo audio | No | Sí | Sí |
| LeapFrog / VTech | Sí | Solo académico | Sí | Sí |
| **KIDBOX** | **Sí** | **Sí** | **Sí** | **Sí** |

### Arquitectura del sistema construido

| Área | Implementación definitiva |
| :-- | :-- |
| Interacción | Táctil (cruceta + 4 botones de acción/sistema), visual (TFT 2.4" 320×240 a color) y auditiva (síntesis I2S de 44.1 kHz). |
| Hardware | Waveshare RP2350-Plus (Dual-Core), pantalla TFT ILI9341 2.4", 8 botones físicos, DAC de audio I2S, PCB v1.0 de 2 capas. Alimentación por el USB-C del módulo: la batería LiPo prevista no se conectó ([CAMBIOS.md](hardware/CAMBIOS.md), cambio 6). |
| Firmware (`Firmware_KIDBOX`) | Arquitectura **Dual-Core** en C++ (Arduino/PlatformIO): **Núcleo 0** gestiona botones con debounce, lógica de juegos, renderizado incremental sin parpadeo, menús bilingües (ES/EN), modo suspensión y limitador parental de tiempo; **Núcleo 1** genera audio I2S en tiempo real mediante cola lock-free con tope máximo de seguridad (`-30 dBFS`). |
| Biblioteca de juegos | **1. Notas Musicales** (secuencias auditivas en 3 dificultades con aceleración progresiva), **2. Memorice** (pares visuales en 3 niveles desbloqueables) y **3. Apple Worm** (15 niveles de puzles espaciales con gravedad). |
| Diagnóstico y extras | **Monitor de Sistema (`SELECT + B`)** navegable con telemetría en vivo (temperatura MCU, RAM, FPS), configuración del limitador parental (1–10 min ON/OFF) y prueba interactiva de botones GPIO; **Modo Suspensión (`SELECT + START`)**; y *Easter egg* de **DOOM** desbloqueable en la pantalla de título (`Abajo, Abajo, Izquierda, Derecha, B, A`). |
| Carcasa y validación | Carcasa ergonómica impresa en 3D validada con usuarios de 6 y 8 años y apoderada (pendiente rotulado físico de botones como mejora post-piloto). |

**Base técnica.** Para simplificar la fabricación frente a la referencia inicial (*ESP32-Emu-Turbo*), la PCB se basó en **[Game★Mite](https://github.com/thwill1000/mmbasic-gamemite)** (CC BY 4.0): placa portadora de 2 capas con componentes THT, Waveshare RP2350-Plus, pantalla ILI9341 de 2.4" y salida de audio DAC en formato horizontal. El diseño está en [`hardware/`](hardware/).

---

## Entrega final (Semana 15)

| Lo que pide la evaluación | Dónde está | Estado |
| :-- | :-- | :-- |
| Perfil de usuario, requisitos y trazabilidad | [DECISIONES.md](DECISIONES.md) | ✅ Evidencia E1–E3 integrada (completar mediciones físicas exactas) |
| Placa: KiCad, BOM, gerbers | [hardware/](hardware/) | ✅ |
| Cambios respecto del diseño | [hardware/CAMBIOS.md](hardware/CAMBIOS.md) | ✅ |
| Bring-up con mediciones y fotos | [hardware/bringup/](hardware/bringup/) | 🟡 Hardware completo validado (pantalla, audio, 8 botones); falta log de consumo y fotos macro |
| Firmware, archivo de pines y cómo cargarlo | [Firmware_KIDBOX/](Firmware_KIDBOX/) · [firmware/](firmware/) | ✅ Firmware Dual-Core completo (3 juegos, limitador, monitor, suspensión y DOOM) |
| CAD, STL, probeta y CMF | [cad/](cad/) | 🟡 Carcasa impresa y probada; agregar rotulado físico de botones (`A/B/SELECT/START`) |
| Experiencia de uso (usuarios y cliente) | [experiencia/](experiencia/) | 🟡 Piloto con 2 niños (6 y 8 años) y 1 madre; el profesor redujo la prueba de 5 a 2 personas. Faltan mediciones de ergonomía |
| Presentación en PDF | [docs/KIDBOX_presentacion_final.pdf](docs/KIDBOX_presentacion_final.pdf) | ✅ |

### Pinout (igual al esquemático, ver [firmware/pines.h](firmware/pines.h))

| Función | GPIO | Pin del módulo | | Función | GPIO | Pin del módulo |
| :-- | :-- | :-- | :-- | :-- | :-- | :-- |
| LCD CS | GP0 | 1 | | SELECT | GP12 | 16 |
| LCD RESET | GP1 | 2 | | START | GP13 | 17 |
| LCD DC | GP2 | 4 | | B | GP14 | 19 |
| LCD MOSI | GP3 | 5 | | A | GP15 | 20 |
| LCD SCK | GP6 | 9 | | DOWN | GP16 | 21 |
| LCD LED (PWM) | GP26 | 31 | | LEFT | GP17 | 22 |
| I2S BCK | GP20 | 26 | | UP | GP18 | 24 |
| I2S LCK | GP21 | 27 | | RIGHT | GP19 | 25 |
| I2S DIN | GP22 | 29 | | 3V3 / GND | — | 36 / 38 (TP1 / TP2) |

Botones con pull-up interno (apretado = LOW). Pantalla con `tft.setRotation(3)`.

### Controles

| Botón o combinación | Qué hace |
| :-- | :-- |
| Cruceta | Moverse en menús y juegos |
| `A` | Aceptar / acción |
| `B` | Volver. Mantenido, sale del Monitor de Sistema |
| `START` | Pausa dentro de un juego |
| `SELECT` | Dentro de un juego: lista de dificultades o de niveles |
| `SELECT + B` | Monitor de Sistema: temperatura, RAM, FPS, límite de sesión (1–10 min, ON/OFF) y prueba de botones |
| `SELECT + START` | Suspender |
| `SELECT + ARRIBA` durante el arranque | Menú BIOS oculto |

### Limitaciones conocidas

- **Límite de sesión:** va de 1 a 10 min (el concepto pide 15–30), viene **apagado** al encender, se apaga solo después de cumplirse, **no se guarda** al desconectar y cualquiera puede cambiarlo desde el Monitor (`SELECT + B`), sin PIN. Para un producto real hay que protegerlo con una combinación o PIN de adulto, guardarlo en flash y dejarlo activo por defecto.
- **Memorice Difícil** tiene 50 s y movimientos limitados, en tensión con "sin penalización punitiva". Fácil y Medio no tienen tiempo.
- **Batería:** no conectada; la consola funciona solo por USB-C.
- **Botones sin rótulos:** los niños tardaron 1–2 min en aprenderlos (hallazgo del piloto, cambio propuesto C1).

### Cómo reproducirlo

1. **Fabricar la placa:** subir [hardware/fabricacion/KIDBOX_gerbers_v1.0.zip](hardware/fabricacion/KIDBOX_gerbers_v1.0.zip) a JLCPCB (2 capas, 1.6 mm). Ver [hardware/README.md](hardware/README.md#pedido-en-jlcpcb).
2. **Comprar y soldar:** BOM en [hardware/KIDBOX/BOM_compra.csv](hardware/KIDBOX/BOM_compra.csv). Orden de soldadura en [hardware/README.md](hardware/README.md#orden-de-soldadura) y armado por etapas en [hardware/bringup/](hardware/bringup/).
3. **Cargar el firmware:** el firmware de la consola es [`Firmware_KIDBOX/`](Firmware_KIDBOX/) (PlatformIO, TFT_eSPI). Instalar [PlatformIO](https://platformio.org/install), conectar el USB-C manteniendo **BOOT** apretado y, desde `Firmware_KIDBOX/`, correr `pio run -t upload`. Los sketches de [`firmware/pruebas/`](firmware/pruebas/) son solo para probar la placa por etapas (Arduino IDE), no son el juego. La primera compilación descarga el toolchain (varios cientos de MB). Si no aparece el puerto, desconectar, mantener **BOOT** al conectar y copiar `Firmware_KIDBOX/.pio/build/pico/firmware.uf2` a la unidad `RP2350`. Ver [firmware/README.md](firmware/README.md).
4. **Imprimir la carcasa:** qué pieza es cada STL en [cad/README.md](cad/README.md#piezas-stl).
5. **Alimentación:** el prototipo funciona enchufado al USB-C del módulo (cargador o power bank). La batería LiPo 103450 prevista no se conectó porque no se consiguió un adaptador para el conector BAT del RP2350-Plus ([CAMBIOS.md](hardware/CAMBIOS.md), cambio 6). Si se agrega, **medir la polaridad con el multímetro antes de conectar**.

### Estructura del repositorio

```
README.md        Este archivo: perfil, pinout, cómo reproducir
DECISIONES.md    Decisión → requisito → evidencia
hardware/        KiCad, BOM, gerbers, CAMBIOS.md, bringup/
Firmware_KIDBOX/ Firmware de la consola (PlatformIO): menú, 3 juegos, límite de sesión
firmware/        pines.h y sketches de prueba de la placa (bring-up)
Simulador_KIDBOX/ Simulador en PC (Python + pygame)
cad/             Fusion 360, STL, probeta, CMF
experiencia/     Prueba con usuarios, hallazgos y cambios
docs/            Presentación final y documentos de la Semana 10
Documentacion/   Investigación y fuentes (propuesta Semana 8)
```

---

## Índice del trabajo

### Entregas

| Semana | Fecha | Entrega | Documentos |
| :-- | :-- | :-- | :-- |
| 8 | 2 oct 2026 | Propuesta del proyecto, ideación y factibilidad (Concepto A vs. B) y BOM preliminar | [Presentación](docs/KIDBOX_presentacion_semana8_2oct.pdf) · [KIDBOX.md](Documentacion/KIDBOX.md) · [Documentacion KIDBOX.pdf](Documentacion/Documentacion%20KIDBOX.pdf) · [Ideación de Conceptos y factibilidad.pdf](Documentacion/Ideación%20de%20Conceptos%20y%20factibilidad.pdf) (el BOM preliminar fue reemplazado por la lista de la Semana 10) |
| 10 | 16 oct 2026 | Requisitos, bocetos, BOM, arquitectura HW/SW, PCB/Gerber y plan de desarrollo | [1. Requisitos](docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md) · [2. Bocetos](docs/2.KIDBOX_Diagramas_Bocetos_Diseno_Fisico.md) · [3. Componentes](docs/3.KIDBOX_Lista_componentes_electrónicos.md) · [4. Arquitectura](docs/4.KIDBOX_Diagrama_arquitectura_del_Sistema.md) · [5. PCB](hardware/) · [6. Plan](docs/6.KIDBOX_Plan_de_Desarrollo.md) |
| 11 | 28 oct 2026 | PCB v1.0 enviada a fabricar | [hardware/](hardware/) |
| 15 | *(confirmar)* | Evaluación del prototipo en mesa | Ver *Entrega final* arriba |

### Documentos del repositorio

| Documento | Contenido |
| :-- | :-- |
| [docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md](docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md) | Requisitos funcionales, requerimientos técnicos y metas físicas. |
| [docs/2.KIDBOX_Diagramas_Bocetos_Diseno_Fisico.md](docs/2.KIDBOX_Diagramas_Bocetos_Diseno_Fisico.md) | Distribución de controles, boceto de la consola, corte lateral y consideraciones mecánicas. |
| [docs/3.KIDBOX_Lista_componentes_electrónicos.md](docs/3.KIDBOX_Lista_componentes_electrónicos.md) | Lista de componentes del producto (BOM), criterio de batería y estado de cada pieza. |
| [docs/4.KIDBOX_Diagrama_arquitectura_del_Sistema.md](docs/4.KIDBOX_Diagrama_arquitectura_del_Sistema.md) | Arquitectura de hardware y software, asignación de pines y flujo del firmware. |
| [docs/6.KIDBOX_Plan_de_Desarrollo.md](docs/6.KIDBOX_Plan_de_Desarrollo.md) | Cronograma hasta la entrega final y matriz de riesgos. |
| [`hardware/`](hardware/) | Diseño de la PCB: especificación, esquemático KiCad, BOM, netlist, gerbers y hojas de datos. |
| [Documentacion/KIDBOX.md](Documentacion/KIDBOX.md) | Propuesta completa: problema, usuario, concepto, evidencia, mercado y 16 referencias. |
| [Documentacion/Ideación de Conceptos y factibilidad.pdf](Documentacion/Ideación%20de%20Conceptos%20y%20factibilidad.pdf) | Comparación de los Conceptos A y B, faltantes y justificación de la elección. |
| [Documentacion/Documentacion KIDBOX.pdf](Documentacion/Documentacion%20KIDBOX.pdf) | Propuesta en PDF (entrega Semana 8). |
| [Documentacion/Componentes_DEC_UAI.xlsx](Documentacion/Componentes_DEC_UAI.xlsx) | Inventario de componentes disponibles en el DEC UAI. |
| `Documentacion/01 Problema - Pantallas en niños/` | Uso de pantallas en la infancia (Common Sense Media, Radiografía Digital). |
| `Documentacion/02 Padres - Por qué entregan pantallas/` | Motivos de los padres (Pew, Centro UC de la Familia, estudios cualitativos). |
| `Documentacion/03 Videojuegos y desarrollo cognitivo/` | Evidencia sobre videojuegos y desarrollo (Kollins, Ducharme, Sauce, Siegler, Piaget). |

---

## Evaluación del curso

Tres entregas de avance (25 %, 35 % y 40 % de la nota de entregas) y una presentación final con un prototipo original. La nota final es `NF = NP × 0,7 + PF × 0,3`.

## Nota sobre los documentos

La carpeta `Documentacion/` contiene artículos e informes de terceros usados como respaldo de la propuesta, y pertenecen a sus autores y editoriales. Los datos citados están referenciados en [KIDBOX.md](Documentacion/KIDBOX.md).

## Licencia y créditos

- **Placa, carcasa y documentación:** [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.es).
- **Firmware y scripts** (`Firmware_KIDBOX/`, `firmware/`, `Simulador_KIDBOX/`, `hardware/scripts/`): MIT.
- Detalle en [LICENSE](LICENSE).

Créditos:
- La PCB se basa en **[Game★Mite](https://github.com/thwill1000/mmbasic-gamemite)** de Thomas Hugo Williams (CC BY 4.0).
- El firmware usa [arduino-pico](https://github.com/earlephilhower/arduino-pico) de Earle F. Philhower III y [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) de Bodmer.
- Las pruebas de bring-up usan Adafruit ILI9341 y Adafruit GFX.
