# DECISIONES.md — Trazabilidad de KIDBOX

Cada decisión de diseño apunta al requisito que la justifica, y cada requisito a la evidencia del usuario que lo originó.
El registro técnico de la PCB (fases, DRC, supuestos) está en [hardware/DECISIONES.md](hardware/DECISIONES.md).

## 1. Perfil de usuario

*(Concreto, para poder decidir: edad, medida de la mano, contexto de uso, qué hace hoy y qué necesita.)*

> Niños y niñas de __ a __ años, palma de __ a __ mm, que juegan __ minutos en ____ (auto, casa, sala de espera), ____ (con o sin un adulto al lado).

**Evidencia:** entrevista u observación de al menos 3 personas del perfil.

| ID | Quién (edad / rol) | Método | Fecha | Qué dijo o hizo (cita breve) |
| :-- | :-- | :-- | :-- | :-- |
| E1 | | Entrevista / observación | | |
| E2 | | | | |
| E3 | | | | |

## 2. Requerimientos → requisitos

| # | Requerimiento (en palabras del usuario) | Evidencia | Métrica | Valor y unidad | ¿Se cumple? (medido) |
| :-- | :-- | :-- | :-- | :-- | :-- |
| R1 | «Que no se me canse la mano» | E_ | Peso con batería | ≤ 250 g | __ g |
| R2 | «Que alcance todos los botones» | E_ | Distancia del pivote del pulgar al botón más lejano | ≤ 39 mm | __ mm |
| R3 | «Que lo pueda encender solo» | E_ | Tiempo para encender sin ayuda | ≤ __ s | __ s |
| R4 | «Que dure todo el viaje» | E_ | Autonomía con la pantalla encendida | ≥ __ h | __ h |
| R5 | «Que se lea la pantalla» | E_ | Altura de la letra en pantalla | ≥ 3 mm | __ mm |
| R6 | | | Grosor máximo | ≤ 35 mm | __ mm |
| R7 | | | | | |

*(Los valores de R1 y R6 vienen de [docs/1.KIDBOX_Requisitos...](docs/1.KIDBOX_Requisitos_y_Requerimientos_Tecnicos.md), sección 4.2. Hay que confirmarlos con evidencia del usuario.)*

## 3. Decisión → requisito → evidencia

| # | Decisión de diseño | Requisito | Evidencia |
| :-- | :-- | :-- | :-- |
| D1 | Controles físicos (cruceta y botones) en vez de pantalla táctil | Sin lógica de scroll | Investigación (Documentacion/KIDBOX.md) + E_ |
| D2 | Formato horizontal de 150 × 70 mm | Ancho 150–170 mm, alto 70–90 mm | E_ |
| D3 | Capuchones redondos Ø9 | R2 (alcance) | E_ |
| D4 | Sin interruptor: se enciende al conectar el USB-C *(placa 2)* | R3 (encender solo) + seguridad eléctrica | Problemas de corriente en los dos primeros intentos (módulo quemado en la placa 1) + recomendación del profesor + E_ |
| D5 | Salida para audífonos, sin parlante | | |
| D6 | Batería en un bolsillo de la carcasa, no pegada a la PCB *(no se conectó: sin adaptador, ver hardware/CAMBIOS.md cambio 6)* | Seguridad pasiva | Sugerencia del profesor |
| D7 | | | |
