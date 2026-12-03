# CAD y encapsulado KIDBOX

Responsable: **Benjamín Fernández**

## Archivos

| Archivo | Qué es | Estado |
| :-- | :-- | :-- |
| `fusion360/KIDBOX_ENSAMBLE_COMPLETO_v1.f3z` | Ensamble en Fusion 360 con la PCB y los componentes | ✅ |
| `fusion360/KIDBOX_BACKUP.f3z` | Respaldo | ✅ |
| `fusion360/final.rar` | Carcasa con botones (17-nov) *(describir el contenido)* | ✅ |
| STEP de la PCB | Exportado desde KiCad (`hardware/KIDBOX/KIDBOX.kicad_pcb` → *Archivo → Exportar → STEP*) | ☐ |
| `stl/` | Un STL por pieza | ☐ |
| `probeta/` | Probeta de holguras: STL, fotos y tabla | ☐ |
| `cmf/` | Ficha CMF (1 página) y render | ☐ |

## Línea de partición

*(Sándwich, bandeja y tapa, o concha: cuál y por qué, ligado a un requisito de [DECISIONES.md](../DECISIONES.md).)*

## Probeta y holguras

La probeta incluye capuchón, esquina de ventana, ranura USB y poste con tornillo. Las medidas se toman con calibre.

| Elemento | Medida nominal (mm) | Medida impresa (mm) | Holgura aplicada a la carcasa (mm) |
| :-- | :-- | :-- | :-- |
| Capuchón de botón Ø9 / agujero | | | |
| Ventana de la pantalla | | | |
| Ranura USB-C | | | |
| Poste M2 / agujero H1–H4 (Ø2.2) | | | |
| Jack de 3.5 mm | | | |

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
