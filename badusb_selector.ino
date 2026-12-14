/*
 * -------------------------------------------------------------
 * Placa: Arduino Leonardo / Pro Micro (ATmega32u4)
 * Al encender lee 1.txt desde la SD e interpreta un subconjunto
 * de DuckyScript.
 *
 * Opcional (comentado): con un switch de 2 posiciones se elige
 * entre 1.txt y 2.txt. Ver "MODO CON SWITCH" en loop().
 *
 * Comandos soportados:
 *   STRING <texto>      -> escribe texto
 *   DELAY <ms>          -> espera
 *   DEFAULTDELAY <ms>   -> retardo automatico tras cada comando
 *   REM <texto>         -> comentario
 *   REPEAT <n>          -> repite la linea anterior n veces
 *   <TECLA> / combos    -> ENTER | GUI r | CTRL ALT DELETE
 *
 * Correcciones aplicadas:
 *   - DELAY / DEFAULTDELAY usan atol() en lugar de atoi() para
 *     evitar el desbordamiento del int de 16 bits en AVR.
 *   - defaultDelay ahora es unsigned long.
 * -------------------------------------------------------------
 */

#include <SPI.h>
#include <SD.h>
#include "Keyboard.h"

// ===== Pines =====
#define SD_CS     10

// ===== Config =====
#define LINE_MAX         256
#define DELAY_ENUMERACION 2500  // ms para que el host reconozca el teclado

// ----- Switch de 2 posiciones (opcional, descomentar para usarlo) -----
// Conexion: un extremo del switch al pin SW_PIN y el otro a GND.
// Con INPUT_PULLUP:  switch abierto = HIGH -> 1.txt ;  a GND = LOW -> 2.txt
// #define SW_PIN 4   // elige cualquier pin digital libre (no uses 10,14,15,16)

File myFile;
bool sdOK = false;
bool yaEjecutado = false;

unsigned long defaultDelay = 0;   // antes unsigned int (16 bits en AVR)
char prevLine[LINE_MAX] = "";

void setup() {
  Serial.begin(9600);

  // pinMode(SW_PIN, INPUT_PULLUP);  // descomentar junto con el "MODO CON SWITCH" de loop()

  Serial.println(F("Inicializando SD..."));
  sdOK = SD.begin(SD_CS);
  Serial.println(sdOK ? F("SD OK") : F("Fallo SD"));

  if (!sdOK) { while (1); }

  // Esperar a que el host detecte el teclado HID
  delay(DELAY_ENUMERACION);
  Keyboard.begin(KeyboardLayout_es_ES);
  delay(500);

  Serial.println(F("Sistema listo"));
}

void loop() {
  if (yaEjecutado) return;   // solo una vez
  yaEjecutado = true;

  // ===== MODO ACTUAL: solo lee 1.txt =====
  Serial.println(F("Ejecutando: 1.txt"));
  runBadUSB("1.txt");

  /* ===== MODO CON SWITCH DE 2 POSICIONES =====
   * Para usarlo:
   *   1. Descomenta "#define SW_PIN 4" en la seccion Config.
   *   2. Descomenta "pinMode(SW_PIN, INPUT_PULLUP);" en setup().
   *   3. Descomenta el bloque de abajo y borra o comenta el MODO ACTUAL.
   *
   *   El switch abierto (HIGH) ejecuta 1.txt; cerrado a GND (LOW) ejecuta 2.txt.
   *
   * const char* archivo = (digitalRead(SW_PIN) == LOW) ? "2.txt" : "1.txt";
   * Serial.print(F("Switch -> "));
   * Serial.println(archivo);
   * runBadUSB(archivo);
   */

  Keyboard.releaseAll();
  Keyboard.end();
  Serial.println(F("Payload terminado"));
}

// ================= BAD USB =================
void runBadUSB(const char* nombreArchivo) {
  myFile = SD.open(nombreArchivo);
  if (!myFile) {
    Serial.print(F("No se pudo abrir: "));
    Serial.println(nombreArchivo);
    return;
  }

  defaultDelay = 0;
  prevLine[0]  = '\0';

  char line[LINE_MAX];
  uint8_t idx = 0;

  while (myFile.available()) {
    char m = myFile.read();
    if (m == '\n') {
      line[idx] = '\0';
      manejarLinea(line);
      idx = 0;
    } else if (m != '\r' && idx < LINE_MAX - 1) {
      line[idx++] = m;
    }
  }
  if (idx > 0) { line[idx] = '\0'; manejarLinea(line); }

  myFile.close();
  Serial.println(F("terminado"));
}

// Gestiona REPEAT y delega el resto en procesarLinea()
void manejarLinea(char* line) {
  if (strncmp(line, "REPEAT", 6) == 0 && (line[6] == ' ' || line[6] == '\0')) {
    int veces = (line[6] == ' ') ? atoi(line + 7) : 0;
    for (int i = 0; i < veces; i++) {
      char tmp[LINE_MAX];
      strncpy(tmp, prevLine, LINE_MAX);
      tmp[LINE_MAX - 1] = '\0';
      procesarLinea(tmp);
    }
  } else {
    strncpy(prevLine, line, LINE_MAX);
    prevLine[LINE_MAX - 1] = '\0';
    procesarLinea(line);
  }
}

void procesarLinea(char* l) {
  if (l[0] == '\0') return;

  char* sp = strchr(l, ' ');

  if (sp == NULL) {
    if (!Press(l)) teclaDesconocida(l);
    Keyboard.releaseAll();
  } else {
    *sp = '\0';
    char* arg = sp + 1;

    if      (strcmp(l, "STRING") == 0) Keyboard.print(arg);
    else if (strcmp(l, "DELAY")  == 0) delay(atol(arg));
    else if (strcmp(l, "REM")    == 0) { /* comentario */ }
    else if (strcmp(l, "DEFAULTDELAY")  == 0 ||
             strcmp(l, "DEFAULT_DELAY") == 0) defaultDelay = atol(arg);
    else {
      *sp = ' ';
      char* tok = strtok(l, " ");
      while (tok != NULL) {
        if (!Press(tok)) teclaDesconocida(tok);
        tok = strtok(NULL, " ");
      }
      Keyboard.releaseAll();
    }
  }

  if (defaultDelay) delay(defaultDelay);
}

bool Press(const char* b) {
  if (strlen(b) == 1) { Keyboard.press(b[0]); return true; }

  if      (!strcmp(b, "ENTER"))                         Keyboard.press(KEY_RETURN);
  else if (!strcmp(b, "CTRL")  || !strcmp(b, "CONTROL"))Keyboard.press(KEY_LEFT_CTRL);
  else if (!strcmp(b, "SHIFT"))                         Keyboard.press(KEY_LEFT_SHIFT);
  else if (!strcmp(b, "ALT"))                           Keyboard.press(KEY_LEFT_ALT);
  else if (!strcmp(b, "GUI")   || !strcmp(b, "WINDOWS"))Keyboard.press(KEY_LEFT_GUI);
  else if (!strcmp(b, "UP")    || !strcmp(b, "UPARROW"))   Keyboard.press(KEY_UP_ARROW);
  else if (!strcmp(b, "DOWN")  || !strcmp(b, "DOWNARROW")) Keyboard.press(KEY_DOWN_ARROW);
  else if (!strcmp(b, "LEFT")  || !strcmp(b, "LEFTARROW")) Keyboard.press(KEY_LEFT_ARROW);
  else if (!strcmp(b, "RIGHT") || !strcmp(b, "RIGHTARROW"))Keyboard.press(KEY_RIGHT_ARROW);
  else if (!strcmp(b, "DELETE")|| !strcmp(b, "DEL"))    Keyboard.press(KEY_DELETE);
  else if (!strcmp(b, "PAGEUP"))                        Keyboard.press(KEY_PAGE_UP);
  else if (!strcmp(b, "PAGEDOWN"))                      Keyboard.press(KEY_PAGE_DOWN);
  else if (!strcmp(b, "HOME"))                          Keyboard.press(KEY_HOME);
  else if (!strcmp(b, "END"))                           Keyboard.press(KEY_END);
  else if (!strcmp(b, "ESC")   || !strcmp(b, "ESCAPE"))Keyboard.press(KEY_ESC);
  else if (!strcmp(b, "INSERT"))                        Keyboard.press(KEY_INSERT);
  else if (!strcmp(b, "TAB"))                           Keyboard.press(KEY_TAB);
  else if (!strcmp(b, "CAPSLOCK"))                      Keyboard.press(KEY_CAPS_LOCK);
  else if (!strcmp(b, "SPACE"))                         Keyboard.press(' ');
  else if (b[0] == 'F') {
    int n = atoi(b + 1);
    if (n >= 1 && n <= 12) { Keyboard.press(KEY_F1 + (n - 1)); return true; }
    return false;
  }
  else return false;

  return true;
}

void teclaDesconocida(const char* b) {
  Serial.print(F("Tecla desconocida: "));
  Serial.println(b);
}
