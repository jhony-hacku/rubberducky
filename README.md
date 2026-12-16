# Duckymicro — RubberDucky con Pro Micro

🔗 **Web en vivo:** https://rubberducky.jonathanmartinezgomz.workers.dev
&nbsp;·&nbsp; [Editor](https://rubberducky.jonathanmartinezgomz.workers.dev/web/)
&nbsp;·&nbsp; [Documentación](https://rubberducky.jonathanmartinezgomz.workers.dev/web/docs.html)
&nbsp;·&nbsp; [Grabar firmware](https://rubberducky.jonathanmartinezgomz.workers.dev/flasher/)

Proyecto para Arduino Pro Micro / Leonardo (ATmega32u4) que ejecuta payloads de
teclado (estilo DuckyScript) leyéndolos desde una tarjeta SD.

La idea central: **el intérprete no vive en el microcontrolador**. Un compilador
web convierte el DuckyScript a un formato plano, y el Arduino solo ejecuta ese
formato línea por línea. Así el Pro Micro queda casi sin carga de RAM (no hay
variables, ni evaluador de expresiones, ni control de flujo a bordo).

### Dos modos de salida

| | DuckyFlat v1 (texto) | **DuckyFlat-HID v2 (keycodes)** |
|-|----------------------|---------------------------------|
| Firmware | `firmware/rubberducky_reader` | `firmware/rubberducky_reader_hid` |
| Librería | `Keyboard` (de Arduino) | **HID-Project** (de NicoHood) |
| `.txt` | texto legible (`T notepad`) | keycodes HID (`H 1100 1200 ...`) |
| Layout | se fija en el firmware (regrabar para cambiar) | **se resuelve al compilar** (se elige por payload) |
| Spec | [`docs/formato.md`](docs/formato.md) | [`docs/formato-hid.md`](docs/formato-hid.md) |

En **v2** el layout se resuelve en el compilador (modelo de
[duckencoder.py](https://github.com/mame82/duckencoder.py), 21 layouts
verificados): el firmware es un reproductor HID puro, sin tablas de idioma.
El coste es que el `.txt` deja de ser legible y **queda atado al idioma** con el
que se compiló. La versión de texto (v1) se mantiene como alternativa.

> **Uso previsto:** equipos propios, un laboratorio aislado (máquinas virtuales
> que controlas) o pruebas de seguridad **autorizadas por escrito**. Inyectar
> pulsaciones en equipos ajenos sin permiso es ilegal.

## Estructura

```
rubberducky/
├── README.md
├── firmware/
│   ├── rubberducky_reader/
│   │   └── rubberducky_reader.ino       Lector de texto (DuckyFlat v1, lib Keyboard)
│   └── rubberducky_reader_hid/
│       └── rubberducky_reader_hid.ino   Reproductor HID (DuckyFlat-HID v2, HID-Project)
├── web/
│   ├── index.html                   Duckymicro Studio (compila/valida/simula)
│   ├── layouts.js                   Bundle de los 21 layouts (lo carga el navegador)
│   └── layouts/                     Un JSON por layout (datos canónicos, para verificar)
├── docs/
│   ├── formato.md                   Especificación DuckyFlat v1 (texto)
│   └── formato-hid.md               Especificación DuckyFlat-HID v2 (keycodes)
├── tools/
│   ├── gen_layouts.py               Genera web/layouts/*.json + layouts.js desde duckencoder
│   ├── verify_layouts.py            Verifica los 21 layouts contra duckencoder.py
│   └── engine_test.js               Prueba de humo del compilador v2 (Node)
└── tests/
    ├── demo.ducky                   Script de prueba en DuckyScript
    ├── demo.compiled.txt            Salida v1 (texto, referencia)
    ├── demo.es.hid.txt              Salida v2 (keycodes HID, layout es)
    ├── verify_layouts.out.txt       Resultado de la verificación de layouts
    └── README.md
```

## Flujo de trabajo

1. Abre `web/index.html` en el navegador (o la versión publicada en claude.ai).
2. Escribe tu DuckyScript, pulsa **Validar** y **Simular** para revisarlo.
3. Elige el **Layout** del teclado del PC destino (arriba, junto a *Compilar*;
   por defecto `es`) y pulsa **Compilar**: obtienes el formato `DuckyFlat-HID v2`.
4. Guarda esa salida en la raíz de la SD como `1.txt` (o `2.txt` si usas el switch).
5. Sube `firmware/rubberducky_reader_hid/rubberducky_reader_hid.ino` al Pro Micro
   una sola vez (necesita la librería **HID-Project**, ver abajo). A partir de ahí,
   para cambiar el payload —o el idioma— solo reemplazas el `.txt` de la SD, sin
   regrabar.

> Si prefieres el `.txt` legible, usa el modo de texto: compila con el compilador
> v1 y sube `firmware/rubberducky_reader/rubberducky_reader.ino` (lib `Keyboard`).

### Instalar HID-Project (solo para el reproductor HID)

En el Arduino IDE: **Herramientas → Administrar bibliotecas…**, busca
**HID-Project** (de NicoHood) e **Instala**. Luego abre
`firmware/rubberducky_reader_hid/rubberducky_reader_hid.ino` y graba como de
costumbre.

## Conexión de la SD (SPI del Pro Micro)

| Módulo SD | Pro Micro |
|-----------|-----------|
| MISO | 14 |
| MOSI | 16 |
| SCK  | 15 |
| CS   | 10 |
| VCC  | 5V (módulo con regulador) |
| GND  | GND |

## Switch opcional de 2 posiciones

Permite elegir entre `1.txt` y `2.txt`. En el `.ino`, descomenta `SW_PIN`, el
`pinMode(...)` de `setup()` y el bloque "MODO CON SWITCH" de `loop()`. Conexión:
un extremo del switch al pin elegido y el otro a GND (usa `INPUT_PULLUP`).

## Layout del teclado (importante)

**Debe coincidir con la distribución del teclado del PC destino, no con el tuyo.**
Si no coincide, los símbolos `@ \ | # ~ { } [ ]` y las tildes/ñ salen cambiados.

Dónde se elige el layout depende del modo:

- **Reproductor HID (v2, recomendado):** el layout se resuelve **al compilar**.
  Elígelo en el desplegable **Layout** de la web (por defecto `es`) antes de
  pulsar *Compilar*. Están los 21 layouts de duckencoder: `be, br, ca, ch, cm,
  cs, de, dk, es, fi, fr, gb, hr, it, no, pt, ru, si, sv, tr, us`. Cambiar de
  idioma solo exige recompilar el `.txt`, **no regrabar el firmware**. El `.txt`
  queda atado a ese idioma.

- **Lector de texto (v1):** el layout se fija en el **firmware**
  (`Keyboard.begin(KeyboardLayout_es_ES)`), y cambiarlo exige regrabar. Ver
  [`docs/formato.md`](docs/formato.md).

> No hay detección automática: el teclado USB no puede saber la distribución del
> PC destino; por eso hay que decírselo (al compilar en v2, o en el firmware en
> v1).

### Verificar los layouts

Los 21 layouts se generan desde las `resources/` de
[duckencoder.py](https://github.com/mame82/duckencoder.py) y se verifican contra
su salida. Para reproducirlo:

```bash
git clone https://github.com/mame82/duckencoder.py /ruta/duckencoder
python -I tools/gen_layouts.py    /ruta/duckencoder web web/layouts.js   # (re)generar
python -I tools/verify_layouts.py /ruta/duckencoder web                  # verificar
node tools/engine_test.js                                                # compilador
```

El último resultado guardado está en
[`tests/verify_layouts.out.txt`](tests/verify_layouts.out.txt) (0 fallos en 4704
comprobaciones codepoint×layout).

## Variación aleatoria de tiempos (jitter)

Por defecto el lector introduce una pequeña **variación aleatoria** en los
tiempos para que la cadencia de pulsación no sea un metrónomo perfecto (un
teclado humano no teclea con intervalos constantes). Esto mejora el realismo en
pruebas de usabilidad y la fiabilidad en entornos —VM, RDP, ciertos gestores de
ventanas— que agrupan o descartan eventos demasiado regulares.

Se configura con constantes en `firmware/rubberducky_reader/rubberducky_reader.ino`:

| Constante | Por defecto | Qué hace |
|-----------|:-----------:|----------|
| `JITTER_DELAY_MS` | `120` | Amplitud `±ms` aplicada a cada `D` (delay explícito). |
| `JITTER_KEY_MS` | `40` | Pausa aleatoria máxima (`0..N` ms) entre cada tecla de un texto `T`. |
| `DELAY_MIN_MS` | `0` | Piso mínimo (ms) de un `D` tras la variación (evita valores negativos). |

- Un `D 500` con `JITTER_DELAY_MS = 120` espera un valor aleatorio en
  `[380, 620]` ms (nunca por debajo de `DELAY_MIN_MS`).
- Con `JITTER_KEY_MS > 0` el texto se teclea carácter a carácter con una pausa
  aleatoria entre teclas; con `0` se escribe de golpe (`Keyboard.print`).
- **Para desactivarlo** y recuperar el comportamiento determinista anterior, pon
  `JITTER_DELAY_MS` y `JITTER_KEY_MS` a `0` y vuelve a grabar el firmware.

El generador se siembra en `setup()` con entropía real
(`randomSeed(analogRead(A0) ^ micros())`); sin eso, `random()` en AVR daría
siempre la misma secuencia.

> No cambia el formato DuckyFlat ni el `.txt` de la SD: es solo cosa del
> firmware. Si cambias solo estas constantes, no hace falta regrabar la SD, solo
> el `.hex`.

El reproductor HID (`firmware/rubberducky_reader_hid`) tiene las **mismas
constantes** de jitter; la única diferencia es que `JITTER_KEY_MS` introduce la
pausa aleatoria entre cada **token `H`** (pulsación) en lugar de entre caracteres
de un `T`.

## Notas de versión

Este repo reemplaza el intérprete embebido anterior (que corría dentro del micro)
por la arquitectura compilador-web + lector. El intérprete sigue existiendo como
simulador dentro de la web, para validar y simular antes de compilar.
