# Formato DuckyFlat-HID v2

Formato plano que produce el compilador web (Duckymicro) y que ejecuta el
**reproductor HID** del Arduino (`firmware/rubberducky_reader_hid`).

A diferencia de [DuckyFlat v1](formato.md) —texto literal + layout resuelto en el
firmware—, en v2 el **layout se resuelve al compilar**: el `.txt` lleva
**keycodes HID crudos** (keycode + modificador). El firmware ya no interpreta
texto ni lleva tablas de idioma: solo reproduce reportes HID.

- **Ventaja:** el idioma se elige por payload (sin regrabar el firmware), el
  firmware es más simple y no arrastra tablas de layout.
- **Coste:** el `.txt` deja de ser legible y **queda atado a un idioma** (el
  layout con el que se compiló).

Modelo y tablas portados de [mame82/duckencoder.py](https://github.com/mame82/duckencoder.py)
(puerto del DuckEncoder de Hak5). La equivalencia con duckencoder está
verificada: ver [`../tests/verify_layouts.out.txt`](../tests/verify_layouts.out.txt).

## Reglas generales

- Un archivo de texto, una **acción por línea**.
- El **primer carácter** de la línea es el *opcode*. Tras él va un espacio
  separador (el lector lo salta) y luego la carga útil.
- Finales de línea `\n` o `\r\n`.
- Codificación **ASCII**. Longitud máxima de línea **256** (buffer del lector):
  el compilador parte las líneas `H` largas en varias (≤ 50 tokens por línea).
- Las líneas de cabecera empiezan por `#` y el reproductor las ignora.

## Opcodes

| Opcode | Significado | Ejemplo | Acción en el Arduino |
|--------|-------------|---------|----------------------|
| `H`    | Keystrokes HID | `H 1100 1200 2800` | por cada token: pulsa keycode+mod y suelta |
| `D`    | Delay en ms | `D 500` | `delay(500)` |
| `#`    | Comentario | `# notepad` | se ignora |

Cualquier línea cuyo primer carácter no sea `H` ni `D` se ignora.

### `H` — keystrokes

Uno o varios **tokens de 4 dígitos hex** `KKMM` separados por espacio:

- `KK` = keycode HID (USB HID Usage Tables, Keyboard/Keypad page `0x07`).
- `MM` = bitmask de modificadores (abajo).

Cada token se pulsa (modificadores + tecla) y se suelta antes del siguiente.
Varios tokens en una línea = secuencia de pulsaciones.

#### Bitmask de modificadores (`MM`)

| Bit | Modificador | Valor |
|-----|-------------|:-----:|
| 0 | L-Ctrl | `0x01` |
| 1 | L-Shift | `0x02` |
| 2 | L-Alt | `0x04` |
| 3 | L-GUI | `0x08` |
| 4 | R-Ctrl | `0x10` |
| 5 | R-Shift | `0x20` |
| 6 | R-Alt (AltGr) | `0x40` |
| 7 | R-GUI | `0x80` |

Coincide con `keyboard.properties` de duckencoder. Si un carácter necesita
varios modificadores (p. ej. `{` en `es` = AltGr+Shift), sus bits se combinan
con **OR** en un solo byte (`0x40 | 0x02 = 0x42`).

### `D` — delay

Un entero de milisegundos. El reproductor usa `atol()` (admite valores grandes).

## Por qué el layout se resuelve aquí

El mismo carácter sale distinto según el idioma, y lo decide el **compilador**:

```
@ en us ->  1F02   (KEY_2 0x1F + Shift 0x02)
@ en es ->  1F40   (KEY_2 0x1F + AltGr 0x40)
```

## Cómo se traduce DuckyScript a DuckyFlat-HID

| DuckyScript | DuckyFlat-HID v2 |
|-------------|------------------|
| `STRING texto` | un token `KKMM` por carácter (resuelto con el layout), agrupados en líneas `H` |
| `STRINGLN texto` | igual + el token de `ENTER` (`2800`) al final |
| `GUI r` | `H 1508` (keycode de `r` en el layout + bit GUI) |
| `CTRL ALT DELETE` | `H 4C05` (keycode `DELETE` 0x4C + Ctrl\|Alt 0x05) |
| `DELAY n` | `D n` (corta el bloque `H` en curso) |
| `DEFAULTDELAY n` | se inserta `D n` tras cada acción |
| `VAR`, `$x=...`, expresiones | se evalúan; no producen líneas |
| `IF/ELSE/END_IF` | solo se compila la rama tomada |
| `WHILE/END_WHILE` | se **desenrolla** |
| `FUNCTION`/llamada | el cuerpo se **inserta** en cada llamada |
| `REPEAT n` | repite la acción anterior n veces |
| `REM`, `REM_BLOCK` | se descartan |

Un carácter que **no existe** en el layout elegido no rompe la compilación:
se **omite** y se añade un *warning* al reporte (igual que hace duckencoder).

## Teclas (nombre → keycode HID)

| Tecla | HID | Tecla | HID |
|-------|:---:|-------|:---:|
| ENTER | `0x28` | DELETE/DEL | `0x4C` |
| ESC/ESCAPE | `0x29` | END | `0x4D` |
| BACKSPACE | `0x2A` | PAGEDOWN | `0x4E` |
| TAB | `0x2B` | RIGHT | `0x4F` |
| SPACE | `0x2C` | LEFT | `0x50` |
| CAPSLOCK | `0x39` | DOWN | `0x51` |
| F1–F12 | `0x3A`–`0x45` | UP | `0x52` |
| PRINTSCREEN | `0x46` | MENU/APP | `0x65` |
| INSERT | `0x49` | HOME | `0x4A` |
| PAGEUP | `0x4B` | | |

Modificadores escribibles a mano: `CTRL`/`CONTROL`=`0x01`, `SHIFT`=`0x02`,
`ALT`=`0x04`, `GUI`/`WINDOWS`=`0x08`. **AltGr** no se escribe a mano: sale del
layout.

## Ejemplo

DuckyScript:
```
STRING notepad
ENTER
```

DuckyFlat-HID v2 (layout `us` o `es`, letras ASCII coinciden):
```
# notepad + ENTER
H 1100 1200 1700 0800 1300 0400 0700
H 2800
```

## Los 21 layouts

`be, br, ca, ch, cm, cs, de, dk, es, fi, fr, gb, hr, it, no, pt, ru, si, sv,
tr, us`, bajo [`../web/layouts/`](../web/layouts/) como JSON
(codepoint → `[keycode, bitmask]`), más el bundle [`../web/layouts.js`](../web/layouts.js)
que carga el navegador. Ambos se generan desde las `resources/` de duckencoder.

> **Nota sobre `ru`:** el layout ruso de duckencoder usa nombres `ISO_8859_5_*`
> que su propio codificador nunca alcanza desde `STRING` (solo genera `ASCII_*`
> e `ISO_8859_1_*`). Por fidelidad se porta igual: en la práctica solo resuelve
> el espacio. No se puede teclear cirílico desde un `STRING` ASCII.
