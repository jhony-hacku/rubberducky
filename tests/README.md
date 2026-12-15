# Pruebas

## demo.ducky → demo.compiled.txt

`demo.ducky` es un script de prueba que ejercita variables, expresiones, `WHILE`,
`IF/ELSE` y `FUNCTION`. `demo.compiled.txt` es su salida esperada en formato
DuckyFlat (generada con el compilador de la web).

### Probar la compilación

Abre `../web/index.html`, pega el contenido de `demo.ducky`, pulsa **Compilar** y
compara el resultado con `demo.compiled.txt`: deben coincidir.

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
