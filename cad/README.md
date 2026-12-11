# CAD y encapsulado KIDBOX

Responsable: **Benjamín Fernández**

## Archivos

| Archivo | Qué es | Estado |
| :-- | :-- | :-- |
| `fusion360/KIDBOX_ENSAMBLE_COMPLETO_v1.f3z` | Ensamble en Fusion 360 con la PCB y los componentes | ✅ |
| `fusion360/KIDBOX_BACKUP.f3z` | Respaldo | ✅ |
| `fusion360/final.rar` | Carcasa con botones (17-nov) *(describir el contenido)* | ✅ |
| STEP de la PCB | Exportado desde KiCad (`hardware/KIDBOX/KIDBOX.kicad_pcb` → *Archivo → Exportar → STEP*) | ☐ |
| `Carcasa/` | Un STL por pieza (ver *Piezas STL*) | ✅ |
| Probeta | Holguras de botones: tabla abajo, fotos en `fotos_impresion/`, STL en `stl/botones_v2/` (sin subir) | 🟡 |
| `cmf/` | Ficha CMF (1 página) y render | ☐ |

## Piezas STL

Los STL de [`Carcasa/`](Carcasa/) tienen nombres de exportación; esta es la pieza que corresponde a cada uno (medidas de la caja que los contiene).

| Archivo | Pieza | Medidas (mm) | Cantidad |
| :-- | :-- | :-- | :-: |
| `SD_AM_105_11.stl` | Tapa frontal (ventana de pantalla, cruceta, A/B, SELECT/START) | 186 × 88 × 12,7 | 1 |
| `SD_AM_105_21.stl` | Tapa trasera | 186 × 88 × 19,6 | 1 |
| `SD_AM_105_31.stl` | Tapa de la batería | 39,6 × 67,6 × 1,2 | 1 |
| `SD_AM_105_41.stl` | Bloque de 12 × 7 mm *(confirmar con Benjamín qué es)* | 12 × 7 × 9,6 | 1 |
| `SD_AM_105_51.stl` | Cruceta | 30 × 30 × 14,7 | 1 |
| `SD_AM_105_61.stl` | Balancín A/B | 24,2 × 24,2 × 14,7 (en diagonal) | 1 |
| `SD_AM_105_72.stl` | Capuchón SELECT/START | 10 × 10 × 8,8 | 2 |

> **Ojo:** la cruceta (`_51`) y el balancín (`_61`) de estos STL son la versión 1, con holguras de 1,9 y 2,6 mm que quedaron sueltas (ver *Probeta y holguras*). La versión 2, con 0,8 y 0,6 mm, todavía no está en el repositorio.

## Línea de partición

*(Sándwich, bandeja y tapa, o concha: cuál y por qué, ligado a un requisito de [DECISIONES.md](../DECISIONES.md).)*

## Probeta y holguras

Medidas con calibre sobre la primera impresión de la tapa frontal y los botones (igual que la lámina 7 de la presentación final).

| Elemento | Diseño (mm) | Medido (mm) | Holgura (mm) |
| :-- | :-- | :-- | :-- |
| Cruceta, ancho del brazo | 7,6 en hueco de 9,6 | 7,5 en 9,4 | 1,9 → v2: 0,8 |
| Balancín A/B, ancho | 10,0 en hueco de 12,6 | 9,98 en 12,6 | 2,6 → v2: 0,6 |
| Capuchón SELECT/START | Ø 7,0 en hueco de 7,6 | Quedó bien | 0,6 (sin cambio) |
| Error de la impresora | — | −0,1 a −0,2 | Los huecos se cierran |

Fotos: [cruceta impresa](fotos_impresion/2026-12-07_cruceta_impresa.jpg) · [tapa frontal impresa](fotos_impresion/2026-12-10_tapa_frontal_impresa.jpg) · video [prueba del pivote de la cruceta](videos/2026-12-07_prueba_cruceta.mp4).

## CMF y lenguaje formal

- Color: ____ · Material: ____ (PLA/PETG, proceso) · Terminación: ____
- Muestras de 30 × 30 mm: *(foto)*
- Familia de tres radios: R__ / R__ / R__ mm
- Tres principios de Rams visibles en el objeto:
  1. ____
  2. ____
  3. ____

## Datos de la PCB que la carcasa debe respetar

Ver la sección *Carcasa: lo que la placa le exige* en [hardware/README.md](../hardware/README.md): placa de 150 × 70 mm, agujeros M2 H1–H4, USB-C del módulo atrás y jack del DAC en el borde inferior. La placa 2 no tiene interruptor (SW10 eliminado, ver [CAMBIOS.md](../hardware/CAMBIOS.md)).
