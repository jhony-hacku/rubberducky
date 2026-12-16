/*
 * -------------------------------------------------------------
 * RubberDucky - REPRODUCTOR HID (formato DuckyFlat-HID v2)
 * Placa: Arduino Leonardo / Pro Micro (ATmega32u4)
 *
 * A diferencia del lector de texto (../rubberducky_reader), este
 * sketch NO lleva tablas de layout ni usa Keyboard.print. El
 * LAYOUT se resuelve en el compilador web (Duckymicro), que emite
 * keycodes HID crudos. Aqui solo se reproducen:
 *
 *   H KKMM [KKMM ...]  -> pulsa keycode (KK) con modificador (MM),
 *                         en hex de 4 digitos. Varios tokens = secuencia.
 *   D<ms>              -> espera ms milisegundos
 *   #<...>             -> comentario (se ignora)
 *
 * Como el layout ya viene resuelto, cambiar de idioma NO exige
 * regrabar: basta recompilar el .txt con otro layout en la web.
 * El coste es que el .txt deja de ser legible y queda atado a un
 * idioma.
 *
 * Dependencia: libreria "HID-Project" de NicoHood.
 *   Arduino IDE -> Herramientas -> Administrar bibliotecas...
 *   -> busca "HID-Project" (de NicoHood) -> Instalar.
 *
 * Bitmask de modificadores (MM), igual que keyboard.properties:
 *   bit0 0x01 L-Ctrl   bit4 0x10 R-Ctrl
 *   bit1 0x02 L-Shift  bit5 0x20 R-Shift
 *   bit2 0x04 L-Alt    bit6 0x40 R-Alt (AltGr)
 *   bit3 0x08 L-GUI    bit7 0x80 R-GUI
 *
 * Uso previsto: equipos propios, laboratorio aislado o pruebas
 * autorizadas por escrito.
 * -------------------------------------------------------------
 */

#include <SPI.h>
#include <SD.h>
#include "HID-Project.h"

// ===== Pines =====
#define SD_CS     10

// ===== Config =====
#define LINE_MAX          256
#define DELAY_ENUMERACION 2500  // ms para que el host reconozca el teclado

// ===== Variacion aleatoria de tiempos (jitter) =====
// Un teclado humano no pulsa con intervalos constantes. Estas constantes
// introducen una pequena variacion aleatoria en los tiempos.
//
//   JITTER_DELAY_MS  amplitud (+/- ms) aplicada a cada D explicito del payload.
//   JITTER_KEY_MS    pausa aleatoria maxima (0..N ms) entre cada token H de una linea.
//   DELAY_MIN_MS     piso minimo (ms) de un D tras aplicar la variacion (evita negativos).
//
// Pon JITTER_DELAY_MS y JITTER_KEY_MS a 0 para un comportamiento determinista.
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

  // Semilla del generador aleatorio con entropia real (A0 flotante + micros()).
  randomSeed(analogRead(A0) ^ micros());

  // pinMode(SW_PIN, INPUT_PULLUP);  // descomentar junto con el MODO CON SWITCH

  Serial.println(F("Inicializando SD..."));
  sdOK = SD.begin(SD_CS);
  Serial.println(sdOK ? F("SD OK") : F("Fallo SD"));
  if (!sdOK) { while (1); }

  delay(DELAY_ENUMERACION);

  // Teclado HID crudo (BootKeyboard): sin tablas de layout. El layout ya
  // viene resuelto en los keycodes del .txt.
  BootKeyboard.begin();

  delay(500);

  Serial.println(F("Reproductor HID listo"));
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

  BootKeyboard.releaseAll();
  Serial.println(F("Payload terminado"));
}

// =========================================================
//  Lectura del archivo plano (igual que el lector de texto)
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
//  Tiempo con variacion aleatoria (jitter) para los D
// =========================================================
void delayJitter(long base) {
  long ms = base;
  if (JITTER_DELAY_MS > 0) ms += random(-JITTER_DELAY_MS, JITTER_DELAY_MS + 1);
  if (ms < DELAY_MIN_MS) ms = DELAY_MIN_MS;
  if (ms > 0) delay(ms);
}

// =========================================================
//  Pulsa UN token HID: keycode + modificador, luego suelta todo.
// =========================================================
void tap(uint8_t key, uint8_t mod) {
  if (mod & 0x01) BootKeyboard.press(KEY_LEFT_CTRL);
  if (mod & 0x02) BootKeyboard.press(KEY_LEFT_SHIFT);
  if (mod & 0x04) BootKeyboard.press(KEY_LEFT_ALT);
  if (mod & 0x08) BootKeyboard.press(KEY_LEFT_GUI);
  if (mod & 0x10) BootKeyboard.press(KEY_RIGHT_CTRL);
  if (mod & 0x20) BootKeyboard.press(KEY_RIGHT_SHIFT);
  if (mod & 0x40) BootKeyboard.press(KEY_RIGHT_ALT);   // AltGr
  if (mod & 0x80) BootKeyboard.press(KEY_RIGHT_GUI);
  if (key) BootKeyboard.press(KeyboardKeycode(key));
  BootKeyboard.releaseAll();
}

// Ejecuta UNA accion plana. Primer caracter = opcode.
void ejecutar(char* l) {
  if (l[0] == '\0') return;
  char op = l[0];
  char* p = l + 1;
  if (*p == ' ') p++;          // un espacio separador tras el opcode

  switch (op) {
    case 'H': {                // uno o varios tokens KKMM
      char* tok = strtok(p, " ");
      while (tok != NULL) {
        long v = strtol(tok, NULL, 16);           // 0xKKMM
        tap((v >> 8) & 0xFF, v & 0xFF);
        if (JITTER_KEY_MS > 0) delay(random(0, JITTER_KEY_MS + 1));
        tok = strtok(NULL, " ");
      }
      break;
    }

    case 'D':                  // delay en ms
      delayJitter(atol(p));
      break;

    default:                   // '#' u otros -> comentario / ignorar
      break;
  }
}
