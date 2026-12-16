# Pruebas

`demo.ducky` es un script de prueba que ejercita variables, expresiones, `WHILE`,
`IF/ELSE` y `FUNCTION`. Tiene dos salidas de referencia:

- `demo.compiled.txt` — **DuckyFlat v1** (texto), para el lector de texto.
- `demo.es.hid.txt` — **DuckyFlat-HID v2** (keycodes HID, layout `es`), para el
  reproductor HID.

## Verificación automática (recomendado)

Desde la raíz del repo, con Node y Python instalados:

```bash
node tools/engine_test.js                 # compilador v2: tokens conocidos, combos, troceado
# (requiere clonar duckencoder.py; ver README principal)
python -I tools/verify_layouts.py /ruta/duckencoder web
```

El resultado guardado de la verificación de los 21 layouts está en
`verify_layouts.out.txt`.

## demo.ducky → demo.es.hid.txt (formato HID v2)

Abre `../web/index.html`, pega el contenido de `demo.ducky`, elige el layout
**es**, pulsa **Compilar** y compara el resultado con `demo.es.hid.txt`: deben
coincidir. Para regenerarlo desde la línea de comandos:

```bash
node -e 'require("fs");' # ver tools/engine_test.js para cargar el motor desde index.html
```

## demo.ducky → demo.compiled.txt (formato de texto v1)

Igual, pero con el compilador de texto v1 (rama `main`): compara con
`demo.compiled.txt`.

### Probar en el hardware

1. Copia `demo.compiled.txt` a la raíz de la SD y renómbralo `1.txt`.
2. Con `rubberducky_reader.ino` cargado, conecta el Pro Micro a un PC **tuyo**.
3. En el Bloc de notas deberías ver:

```
El total calculado es 11
Linea numero 1
Linea numero 2
Linea numero 3
Linea numero 4
Linea numero 5
El numero 7 es impar
  -> Hola desde una funcion
  -> Hola desde una funcion
  -> Hola desde una funcion
FIN DE LA DEMO
```

Esa salida confirma que la compilación (expresiones, bucle desenrollado,
condicional y función insertada) y el lector funcionan igual que el intérprete
embebido original.

## Añadir más pruebas

Crea un `nombre.ducky`, compílalo en la web, guarda la salida como
`nombre.compiled.txt` y anota aquí qué debería verse al ejecutarlo.
