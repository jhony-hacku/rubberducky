/*
 * Prueba de humo del compilador DuckyFlat-HID v2.
 * Carga el motor REAL embebido en web/index.html + web/layouts.js (sin copiarlo)
 * y comprueba tokens conocidos, troceado de lineas H y combos.
 *
 * Uso:  node tools/engine_test.js
 */
"use strict";
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const webDir = path.join(__dirname, "..", "web");
const html = fs.readFileSync(path.join(webDir, "index.html"), "utf8");
const layoutsJs = fs.readFileSync(path.join(webDir, "layouts.js"), "utf8");

// Extrae el bloque <script> que define el motor (contiene "root.DuckyEngine").
let engineJs = null;
const re = /<script>([\s\S]*?)<\/script>/g;
let m;
while ((m = re.exec(html)) !== null) {
  if (m[1].indexOf("root.DuckyEngine") !== -1) { engineJs = m[1]; break; }
}
if (!engineJs) { console.error("No se encontro el bloque del motor en index.html"); process.exit(2); }

const sandbox = { window: {}, module: undefined };
sandbox.globalThis = sandbox;
vm.createContext(sandbox);
vm.runInContext(layoutsJs, sandbox, { filename: "layouts.js" });
vm.runInContext(engineJs, sandbox, { filename: "engine.js" });
const E = sandbox.window.DuckyEngine;
if (!E) { console.error("DuckyEngine no se inicializo"); process.exit(2); }

let pass = 0, fail = 0;
function check(name, got, want) {
  if (got === want) { pass++; console.log("  OK  " + name); }
  else { fail++; console.log("  XX  " + name + "\n        esperado: " + want + "\n        obtenido: " + got); }
}
// Devuelve solo las lineas de accion (sin cabecera #).
function body(src, layout) {
  const c = E.compile(src, layout);
  if (c.errors.length) return "ERRORES: " + JSON.stringify(c.errors);
  return c.output.split("\n").filter(l => l && l[0] !== "#").join("\n");
}

console.log("Compilador DuckyFlat-HID v2 — prueba de humo\n");

// 1) notepad + ENTER (us y es dan el mismo keycode para letras ASCII)
check("notepad us", body("STRING notepad", "us"), "H 1100 1200 1700 0800 1300 0400 0700");
check("STRINGLN anade ENTER (2800)", body("STRINGLN notepad", "us"),
      "H 1100 1200 1700 0800 1300 0400 0700 2800");

// 2) @ cambia con el layout
check("@ en us (Shift+2)", body("STRING @", "us"), "H 1F02");
check("@ en es (AltGr+2)", body("STRING @", "es"), "H 1F40");

// 3) combos
check("GUI r", body("GUI r", "us"), "H 1508");
check("CTRL ALT DELETE", body("CTRL ALT DELETE", "us"), "H 4C05");
check("ENTER sola", body("ENTER", "us"), "H 2800");

// 4) multi-modificador OR-colapsado: '{' en es = KEY_LEFT_BRACE(2F) | RALT|SHIFT(42)
check("{ en es (AltGr+Shift)", body("STRING {", "es"), "H 2F42");

// 5) caracter fuera del layout -> warning, no rompe (ñ no existe en 'es' de duckencoder)
(function () {
  const c = E.compile("STRING ñ", "es");
  check("ñ en es: sin error", String(c.errors.length), "0");
  check("ñ en es: genera warning", String(c.warnings.length >= 1), "true");
})();

// 6) troceado: 120 'a' -> lineas H de <=256 chars, y en total 120 tokens 0400
(function () {
  const c = E.compile("STRING " + "a".repeat(120), "us");
  const hLines = c.output.split("\n").filter(l => l[0] === "H");
  const tokens = hLines.join(" ").trim().split(/\s+/).filter(t => t !== "H");
  const maxLen = Math.max.apply(null, hLines.map(l => l.length));
  check("120 'a' -> 120 tokens", String(tokens.length), "120");
  check("120 'a' -> todos 0400", String(tokens.every(t => t === "0400")), "true");
  check("lineas H <= 256 chars", String(maxLen <= 256), "true");
})();

// 7) cabecera y layout reportado
(function () {
  const c = E.compile("STRING a", "de");
  check("cabecera menciona layout=de", String(c.output.indexOf("layout=de") !== -1), "true");
  check("c.layout == de", c.layout, "de");
})();

console.log("\n" + pass + " OK, " + fail + " fallos");
process.exit(fail ? 1 : 0);
