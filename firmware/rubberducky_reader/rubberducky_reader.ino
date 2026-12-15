/*
 * -------------------------------------------------------------
 * RubberDucky - LECTOR MINIMO (formato DuckyFlat v1)
 * Placa: Arduino Leonardo / Pro Micro (ATmega32u4)
 *
 * Este sketch NO interpreta DuckyScript. La compilacion
 * (variables, expresiones, IF/WHILE/FUNCTION) la hace la web
 * "DuckyScript Studio". Aqui solo se leen acciones planas:
 *
 *   T<texto>   -> escribe el texto literal (Keyboard.print)
 *   K<teclas>  -> pulsa una tecla o combo (ej. "K GUI r")
 *   D<ms>      -> espera ms milisegundos
 *   #<...>     -> comentario (se ignora)
 *
 * Al mover el interprete a la web, el micro queda casi sin
 * carga: no hay tablas de variables, ni evaluador, ni seek().
 *
 * Uso previsto: equipos propios, laboratorio aislado o pruebas
 * autorizadas por escrito.
 * -------------------------------------------------------------
 */

#include <SPI.h>
#include <SD.h>
#include "Keyboard.h"

// ===== Pines =====
#define SD_CS     10

// ===== Config =====
#define LINE_MAX          256
#define DELAY_ENUMERACION 2500  // ms para que el host reconozca el teclado

// ===== Variación aleatoria de tiempos (jitter) =====
// Un teclado humano no pulsa con intervalos constantes. Estas constantes
// introducen una pequeña variación aleatoria en los tiempos para que la
// cadencia no sea un metrónomo perfecto.
//
//   JITTER_DELAY_MS  amplitud (+/- ms) aplicada a cada D explícito del payload.
//   JITTER_KEY_MS    pausa aleatoria máxima (0..N ms) entre cada tecla de un texto T.
//   DELAY_MIN_MS     piso mínimo (ms) de un D tras aplicar la variación (evita negativos).
//
// Pon JITTER_DELAY_MS y JITTER_KEY_MS a 0 para recuperar el comportamiento
// determinista actual (D exacto y texto escrito de golpe con Keyboard.print).
#define JITTER_DELAY_MS   120
#define JITTER_KEY_MS     40
#define DELAY_MIN_MS      0

// ----- Switch de 2 posiciones (opcional, descomentar para usarlo) -----
// Conexion: un extremo al pin SW_PIN y el otro a GND.
// Con INPUT_PULLUP:  abierto = HIGH -> 1.txt ;  a GND = LOW -> 2.txt
// #define SW_PIN 4   // pin digital libre (no uses 10,14,15,16)

File myFile;
bool sdOK = false;
bool yaEjecutado = false;

void setup() {
  Serial.begin(9600);

  // Semilla del generador aleatorio con entropía real: sin esto, random()
  // en AVR produce siempre la misma secuencia. A0 suele quedar flotante
  // (ruido analógico) y micros() añade variación temporal del arranque.
  randomSeed(analogRead(A0) ^ micros());

  // pinMode(SW_PIN, INPUT_PULLUP);  // descomentar junto con el MODO CON SWITCH

  Serial.println(F("Inicializando SD..."));
  sdOK = SD.begin(SD_CS);
  Serial.println(sdOK ? F("SD OK") : F("Fallo SD"));
  if (!sdOK) { while (1); }

  delay(DELAY_ENUMERACION);

  // ===== LAYOUT DEL TECLADO (IMPORTANTE) =====
  // Debe coincidir con la distribucion del teclado del PC DESTINO, no con el tuyo.
  // Si no coincide, los simbolos @ \ | # ~ { } [ ] y las tildes/enie saldran mal.
  // Para cambiarlo: edita la linea de abajo y vuelve a grabar el firmware.
  // Disponibles (segun version de la libreria Keyboard):
  //   KeyboardLayout_en_US  KeyboardLayout_es_ES  KeyboardLayout_de_DE
  //   KeyboardLayout_fr_FR  KeyboardLayout_it_IT  KeyboardLayout_pt_PT
  //   KeyboardLayout_sv_SE  KeyboardLayout_da_DK  KeyboardLayout_hu_HU
  Keyboard.begin(KeyboardLayout_es_ES);

  delay(500);

  Serial.println(F("Lector listo"));
}

void loop() {
  if (yaEjecutado) return;
  yaEjecutado = true;

  // ===== MODO ACTUAL: solo lee 1.txt =====
  Serial.println(F("Ejecutando: 1.txt"));
  runFile("1.txt");

  /* ===== MODO CON SWITCH DE 2 POSICIONES =====
   * 1. Descomenta "#define SW_PIN 4" en Config.
   * 2. Descomenta "pinMode(SW_PIN, INPUT_PULLUP);" en setup().
   * 3. Descomenta esto y comenta el MODO ACTUAL de arriba.
   *
   * const char* archivo = (digitalRead(SW_PIN) == LOW) ? "2.txt" : "1.txt";
   * Serial.print(F("Switch -> ")); Serial.println(archivo);
   * runFile(archivo);
   */

  Keyboard.releaseAll();
  Keyboard.end();
  Serial.println(F("Payload terminado"));
}

// =========================================================
//  Lectura del archivo plano
// =========================================================
void runFile(const char* nombreArchivo) {
  myFile = SD.open(nombreArchivo);
  if (!myFile) {
    Serial.print(F("No se pudo abrir: "));
    Serial.println(nombreArchivo);
    return;
  }

  char line[LINE_MAX];
  uint16_t idx = 0;
  while (myFile.available()) {
    char c = myFile.read();
    if (c == '\n') {
      line[idx] = '\0';
      ejecutar(line);
      idx = 0;
    } else if (c != '\r' && idx < LINE_MAX - 1) {
      line[idx++] = c;
    }
  }
  if (idx > 0) { line[idx] = '\0'; ejecutar(line); }

  myFile.close();
  Serial.println(F("terminado"));
}

// =========================================================
//  Tiempos con variación aleatoria (jitter)
// =========================================================

// Espera 'base' ms con una variación aleatoria de +/- JITTER_DELAY_MS,
// nunca por debajo de DELAY_MIN_MS (así no se generan valores negativos).
void delayJitter(long base) {
  long ms = base;
  if (JITTER_DELAY_MS > 0) ms += random(-JITTER_DELAY_MS, JITTER_DELAY_MS + 1);
  if (ms < DELAY_MIN_MS) ms = DELAY_MIN_MS;
  if (ms > 0) delay(ms);
}

// Escribe un texto. Con JITTER_KEY_MS == 0 usa el camino rápido de siempre
// (Keyboard.print de golpe). Con JITTER_KEY_MS > 0 lo teclea carácter a
// carácter con una pausa aleatoria (0..JITTER_KEY_MS ms) entre teclas.
void typeText(const char* s) {
  if (JITTER_KEY_MS <= 0) { Keyboard.print(s); return; }
  for (const char* c = s; *c; c++) {
    Keyboard.print(*c);
    delay(random(0, JITTER_KEY_MS + 1));
  }
}

// Ejecuta UNA accion plana. Primer caracter = opcode.
void ejecutar(char* l) {
  if (l[0] == '\0') return;
  char op = l[0];
  char* p = l + 1;
  if (*p == ' ') p++;          // un espacio separador tras el opcode

  switch (op) {
    case 'T':                  // texto literal
      typeText(p);
      break;

    case 'D':                  // delay en ms
      delayJitter(atol(p));
      break;

    case 'K': {                // tecla o combo
      char* tok = strtok(p, " ");
      while (tok != NULL) {
        if (!Press(tok)) {
          Serial.print(F("Tecla desconocida: "));
          Serial.println(tok);
        }
        tok = strtok(NULL, " ");
      }
      Keyboard.releaseAll();
      break;
    }

    default:                   // '#' u otros -> comentario / ignorar
      break;
  }
}

// =========================================================
//  Mapa de teclas (igual que el intérprete, sin cambios)
// =========================================================
bool Press(const char* b) {
  if (strlen(b) == 1) { Keyboard.press(b[0]); return true; }

  if      (!strcmp(b, "ENTER"))                          Keyboard.press(KEY_RETURN);
  else if (!strcmp(b, "CTRL")  || !strcmp(b, "CONTROL")) Keyboard.press(KEY_LEFT_CTRL);
  else if (!strcmp(b, "SHIFT"))                          Keyboard.press(KEY_LEFT_SHIFT);
  else if (!strcmp(b, "ALT"))                            Keyboard.press(KEY_LEFT_ALT);
  else if (!strcmp(b, "GUI")   || !strcmp(b, "WINDOWS")) Keyboard.press(KEY_LEFT_GUI);
  else if (!strcmp(b, "UP")    || !strcmp(b, "UPARROW"))    Keyboard.press(KEY_UP_ARROW);
  else if (!strcmp(b, "DOWN")  || !strcmp(b, "DOWNARROW"))  Keyboard.press(KEY_DOWN_ARROW);
  else if (!strcmp(b, "LEFT")  || !strcmp(b, "LEFTARROW"))  Keyboard.press(KEY_LEFT_ARROW);
  else if (!strcmp(b, "RIGHT") || !strcmp(b, "RIGHTARROW")) Keyboard.press(KEY_RIGHT_ARROW);
  else if (!strcmp(b, "DELETE")|| !strcmp(b, "DEL"))     Keyboard.press(KEY_DELETE);
  else if (!strcmp(b, "BACKSPACE"))                      Keyboard.press(KEY_BACKSPACE);
  else if (!strcmp(b, "PAGEUP"))                         Keyboard.press(KEY_PAGE_UP);
  else if (!strcmp(b, "PAGEDOWN"))                       Keyboard.press(KEY_PAGE_DOWN);
  else if (!strcmp(b, "HOME"))                           Keyboard.press(KEY_HOME);
  else if (!strcmp(b, "END"))                            Keyboard.press(KEY_END);
  else if (!strcmp(b, "ESC")   || !strcmp(b, "ESCAPE"))  Keyboard.press(KEY_ESC);
  else if (!strcmp(b, "INSERT"))                         Keyboard.press(KEY_INSERT);
  else if (!strcmp(b, "TAB"))                            Keyboard.press(KEY_TAB);
  else if (!strcmp(b, "CAPSLOCK"))                       Keyboard.press(KEY_CAPS_LOCK);
  else if (!strcmp(b, "SPACE"))                          Keyboard.press(' ');
  else if (b[0] == 'F') {
    int n = atoi(b + 1);
    if (n >= 1 && n <= 12) { Keyboard.press(KEY_F1 + (n - 1)); return true; }
    return false;
  }
  else return false;

  return true;
}
