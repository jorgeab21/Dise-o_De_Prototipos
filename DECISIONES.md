# DECISIONES.md — Trazabilidad de KIDBOX

Cada decisión de diseño apunta al requisito que la justifica, y cada requisito a la evidencia del usuario que lo originó.
El registro técnico de la PCB (fases, DRC, supuestos) está en [hardware/DECISIONES.md](hardware/DECISIONES.md).

## 1. Perfil de usuario

> Niños y niñas de **6 a 10 años**, palma de **76 a 95 mm** de largo (y **64 a 76 mm** de ancho), que juegan **15 a 30 minutos** en **casa, viajes en auto o salas de espera**, **de forma autónoma (con supervisión indirecta de un adulto que busca controlar el tiempo y el contenido sin conflictos)**.

**Evidencia:** observación directa y entrevistas semiestructuradas con usuarios del perfil y decisora de compra (piloto de 3 participantes: 2 niños y 1 apoderada; el profesor redujo la prueba de 5 a 2 personas por tiempo). Sin nombres: P1, P2 y A1. Detalle en [experiencia/README.md](experiencia/README.md).

| ID | Quién (edad / rol) | Método | Fecha | Qué dijo o hizo (cita breve) |
| :-- | :-- | :-- | :-- | :-- |
| E1 | P1 (6 años, usuario) | Observación de uso libre y entrevista (sin explicación previa) | Dic 2026 | «La encontré bonita»; agarró la consola de inmediato sin tapar la pantalla, le gustaron los sonidos y completó los juegos sin frustrarse; tardó 1–2 min en aprender los botones por falta de rótulos físicos. *(Con registro fotográfico de agarre).* |
| E2 | P2 (8 años, usuario) | Observación de uso libre y entrevista (sin explicación previa) | Dic 2026 | Agarre cómodo y navegación intuitiva; completó los niveles sin dificultad ni molestias físicas; presentó la misma curva inicial de 1–2 min para identificar los botones sin serigrafía. *(Sin fotos por privacidad parental).* |
| E3 | A1, madre de P1 (apoderada / cliente) | Entrevista semiestructurada | Dic 2026 | Valoró despreocuparse del acceso a internet y del contenido, destacó el limitador de tiempo integrado para evitar que pase todo el día frente a la pantalla, confirmó utilidad para entretenerlo con autonomía y expresó disposición de pago. |

## 2. Requerimientos → requisitos

| # | Requerimiento (en palabras del usuario) | Evidencia | Métrica | Valor y unidad | ¿Se cumple? (medido) |
| :-- | :-- | :-- | :-- | :-- | :-- |
| R1 | «Que no se me canse la mano» | E1, E2 | Peso con batería | ≤ 250 g | **Por medir** en balanza (sin fatiga reportada en E1, E2) |
| R2 | «Que alcance todos los botones» | E1, E2 | Distancia del pivote del pulgar al botón más lejano | ≤ 39 mm | **Por medir** en la carcasa (alcance cómodo observado en E1, E2) |
| R3 | «Que lo pueda encender solo» | E1, E2 | Tiempo para encender sin ayuda | ≤ 10 s | `~5–8 s` (encendido autónomo sin ayuda) |
| R4 | «Que dure todo el viaje» | E3 | Autonomía con la pantalla encendida | ≥ 2 h | **N/A:** la batería no se conectó ([CAMBIOS.md](hardware/CAMBIOS.md), cambio 6); el prototipo funciona por USB-C |
| R5 | «Que se lea la pantalla» | E1, E2 | Altura de la letra en pantalla | ≥ 3 mm | **Sí** (TFT 2.4" 320×240, brillo 20–100 %, sin oclusión) |
| R6 | «Que sea compacta y fácil de guardar» | E1, E3 | Grosor máximo | ≤ 35 mm | **Sí:** 30,3 mm (lámina 6 de la presentación final) |
| R7 | «Que no esté todo el día pegado y no entre a internet» | E3 | Conectividad externa + temporizador de sesión con suspensión automática | 0 conexiones + límite de sesión de 15–30 min | **Parcial:** sin WiFi ni Bluetooth. El límite existe pero va de 1 a 10 min (no hay 15–30), viene apagado, se desactiva desde el Monitor sin PIN y no se guarda al desconectar (ver *Limitaciones conocidas* en el [README](README.md#limitaciones-conocidas)) |
| R8 | «Que proteja sus oídos y no frustre al jugar» | E1, E2, E3 | Tope máximo de amplitud de audio + juegos sin castigo punitivo | ≤ -30 dBFS (3 % amplitud máx.) | **Sí** (audio I2S limitado en Núcleo 1; 100 % juegos completados) |
| R9 | «Que se entienda qué hace cada botón al primer uso» *(hallazgo piloto)* | E1, E2 | Tiempo de identificación de botones en primer uso | ≤ 15 s | `60–120 s` (requiere rotulado físico en carcasa) |

*(Los valores base de R1 y R6 provienen de [docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md](docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md), sección 4.2, confirmados cualitativamente en E1–E3).*

## 3. Decisión → requisito → evidencia

| # | Decisión de diseño | Requisito | Evidencia |
| :-- | :-- | :-- | :-- |
| D1 | Controles físicos (cruceta y botones) en vez de pantalla táctil | Sin lógica de scroll y motricidad infantil | Investigación ([Documentacion/KIDBOX.md](Documentacion/KIDBOX.md)) + E1, E2 |
| D2 | Formato horizontal de 150 × 70 mm (pantalla central, controles laterales) | Ancho 150–170 mm, alto 70–90 mm; evitar oclusión de pantalla (R5) | E1, E2 |
| D3 | Capuchones redondos Ø9 | R2 (alcance del pulgar) | E1, E2 |
| D4 | Sin interruptor: se enciende al conectar el USB-C *(placa 2)* | R3 (encender solo) + seguridad eléctrica | Problemas de corriente en los dos primeros intentos (módulo quemado en la placa 1) + recomendación del profesor + E1, E2 |
| D5 | Salida de audio por DAC I2S con tope de volumen por firmware (-30 dBFS máx., default -35 dBFS) | R8 (protección auditiva y feedback sonoro claro) | E1, E2 |
| D6 | Batería LiPo alojada en bolsillo de la carcasa, separada de la PCB *(no se conectó: sin adaptador, ver [hardware/CAMBIOS.md](hardware/CAMBIOS.md) cambio 6)* | Seguridad pasiva | Sugerencia del profesor |
| D7 | Limitador parental de tiempo integrado en Monitor de Sistema (`SELECT + B`) con aviso visual/sonoro y suspensión automática | R7 (control de tiempo sin conflicto adulto-niño) | E3 |
| D8 | Arquitectura Dual-Core en RP2350 (Núcleo 0: UI y juegos con redibujado incremental sin parpadeo; Núcleo 1: audio I2S en tiempo real) | R5, R8 (fluidez visual y respuesta inmediata de botones) | E1, E2 |
| D9 | Biblioteca cerrada de 3 juegos cognitivos (Notas Musicales, Memorice, Apple Worm) con dificultad progresiva y sin penalización | R7, R8 (atención, memoria de trabajo y tolerancia a la frustración) | Investigación + E1, E2, E3 |
| D10 | Incorporar rótulos físicos en relieve o serigrafía (`A`, `B`, `SELECT`, `START`) en la carcasa *(iteración post-prueba)* | R9 (reducir curva inicial de aprendizaje de 1–2 min) | E1, E2 |
