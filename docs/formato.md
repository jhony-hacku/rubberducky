# Formato DuckyFlat v1

Formato plano que produce el compilador web y que ejecuta el lector del Arduino.
El objetivo es que el microcontrolador **no interprete nada**: solo lee una acción
por línea y la ejecuta. Todo lo "inteligente" (variables, expresiones, `IF`,
`WHILE`, `FUNCTION`) ya se resolvió en el navegador al compilar.

## Reglas generales

- Un archivo de texto, una **acción por línea**.
- El **primer carácter** de la línea es el *opcode*. Tras él puede ir un espacio
  separador (el lector lo salta) y luego la carga útil.
- Finales de línea `\n` o `\r\n` (da igual).
- Longitud máxima de línea: **256** caracteres (el lector trunca lo que sobre).
  El compilador parte los `STRING` largos en varias líneas `T`.
- Codificación recomendada: **ASCII**. Caracteres fuera de ASCII dependen del
  layout del teclado del PC destino.

## Opcodes

| Opcode | Significado | Ejemplo | Acción en el Arduino |
|--------|-------------|---------|----------------------|
| `T`    | Texto literal | `T notepad` | `Keyboard.print("notepad")` |
| `K`    | Tecla o combo | `K GUI r` | pulsa cada token y suelta todo |
| `D`    | Delay en ms | `D 500` | `delay(500)` |
| `#`    | Comentario | `# nota` | se ignora |

Cualquier línea cuyo primer carácter no sea `T`, `K` ni `D` se ignora (por eso
`#` sirve de comentario).

### `T` — texto
La carga útil es el texto literal, tal cual, incluidos los espacios internos.
El lector salta **un** espacio tras la `T`. Para escribir un texto que empieza
con espacio, el compilador deja dos: `T  hola` escribe ` hola`.

### `K` — teclas y combos
Tokens separados por espacio. Se pulsan todos a la vez y se sueltan juntos.
Nombres válidos (igual que el intérprete):
`ENTER, CTRL/CONTROL, SHIFT, ALT, GUI/WINDOWS, UP, DOWN, LEFT, RIGHT,
DELETE/DEL, BACKSPACE, PAGEUP, PAGEDOWN, HOME, END, ESC/ESCAPE, INSERT, TAB,
CAPSLOCK, SPACE, F1..F12`, y cualquier carácter suelto (ej. `r`).

Ejemplos: `K ENTER`, `K GUI r`, `K CTRL ALT DELETE`.

### `D` — delay
Un entero de milisegundos. El lector usa `atol()`, así que admite valores
grandes (no se limita a 32767 como `atoi`).

## Cómo se traduce DuckyScript a DuckyFlat

| DuckyScript | DuckyFlat |
|-------------|-----------|
| `STRING texto` | `T texto` (partido en trozos si es largo) |
| `STRINGLN texto` | `T texto` + `K ENTER` |
| `DELAY n` | `D n` |
| `GUI r` | `K GUI r` |
| `DEFAULTDELAY n` | se inserta `D n` tras cada acción |
| `VAR`, `$x=...`, expresiones | se evalúan; no producen líneas |
| `IF/ELSE/END_IF` | solo se compila la rama tomada |
| `WHILE/END_WHILE` | se **desenrolla** (una copia por iteración) |
| `FUNCTION`/llamada | el cuerpo se **inserta** en cada llamada |
| `REPEAT n` | repite la acción anterior n veces |
| `REM`, `REM_BLOCK` | se descartan |

## Ejemplo

DuckyScript:
```
VAR $i = 1
WHILE $i <= 2
  STRINGLN hola $i
  $i = $i + 1
END_WHILE
```

DuckyFlat resultante:
```
T hola 1
K ENTER
T hola 2
K ENTER
```

## Implicación de diseño

Desenrollar bucles cambia **RAM del micro por espacio en la SD**: un `WHILE` que
corre 1000 veces genera 1000 bloques de líneas, pero el Arduino las lee de una en
una, así que su memoria no crece. Ese es justamente el objetivo: quitarle
responsabilidad (y RAM) al Pro Micro.
