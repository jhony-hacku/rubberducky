#!/usr/bin/env python3
"""
Verifica que web/layouts/<lang>.json coincide EXACTAMENTE con lo que resuelve
duckencoder.py (mame82) para cada layout -l <lang>.

Como funciona
-------------
En lugar de leer out.bin y re-emparejar bytes (ambiguo cuando duckencoder
concatena 2 modificadores para un solo carácter, p. ej. '{' en 'es' -> bytes
2F 40 02), este script importa y ejecuta la PROPIA función de duckencoder
`DuckEncoder.ASCIIChar2USBBytes` como oráculo. Esa es la misma función que
produce out.bin, así que comparar contra ella equivale a comparar contra el
binario, pero sin la ambigüedad de realineado.

Para cada codepoint 0x20..0xFF y cada layout:
  oráculo  = ASCIIChar2USBBytes(char)  -> colapsa modificadores con OR
  nuestro  = web/layouts/<lang>.json[codepoint]
Deben ser idénticos (o ambos "sin entrada").

El único caso donde los BYTES CRUDOS de duckencoder difieren de nuestro token
es el de caracteres con 2 modificadores: duckencoder escribe los dos bytes de
modificador por separado (un bug latente de alineado), mientras que el token
HID correcto los combina con OR. Esos casos se listan aparte como
"CONCAT-QUIRK" y NO cuentan como fallo: el par (keycode, OR-modificadores) sí
coincide, que es lo que ejecuta el firmware HID.

Uso:
    python -I tools/verify_layouts.py <dir_duckencoder> [dir_web]

    <dir_duckencoder>  carpeta del repo mame82/duckencoder.py (con resources/)
    [dir_web]          carpeta web/ del proyecto (por defecto: ./web)
"""
import sys, os, io, json, importlib.util, contextlib

LAYOUTS = ["be","br","ca","ch","cm","cs","de","dk","es","fi","fr","gb",
           "hr","it","no","pt","ru","si","sv","tr","us"]


def read_resource_latin1(filename):
    """Port de DuckEncoder.readResource, en latin-1 (los .properties no son UTF-8)."""
    result = {}
    with open(filename, "r", encoding="latin-1") as f:
        lines = f.readlines()
    for l in lines:
        l = l.split("//")[0].strip().replace("\r\n", "").replace("\n", "")
        if not l:
            continue
        key, _, val = l.partition("=")
        result[key.strip()] = val.strip()
    return result


def load_duckencoder(duck_dir):
    path = os.path.join(duck_dir, "duckencoder.py")
    spec = importlib.util.spec_from_file_location("duckencoder", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    # Parchea el lector para no reventar con cp1252 en Windows; la lógica de
    # resolución (ASCIIChar2USBBytes) queda intacta: ese es el oráculo.
    mod.DuckEncoder.readResource = staticmethod(read_resource_latin1)
    return mod.DuckEncoder


def oracle_pair(DE, cp, keyProp, langProp):
    """(keycode, mod_OR), 'CONCAT' si duckencoder usó >1 byte de modificador, o None."""
    ch = chr(cp)
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        data = DE.ASCIIChar2USBBytes(ch, keyProp, langProp)
    if not data:
        return None
    key = ord(data[0])
    mods = [ord(b) for b in data[1:]]
    mod = 0
    for m in mods:
        mod |= m
    concat = len([m for m in mods if m != 0]) > 1
    return (key, mod, concat)


def main():
    duck_dir = sys.argv[1]
    web_dir = sys.argv[2] if len(sys.argv) > 2 else "web"
    DE = load_duckencoder(duck_dir)
    keyProp = read_resource_latin1(os.path.join(duck_dir, "resources", "keyboard.properties"))

    total_checked = 0
    total_fail = 0
    total_quirk = 0
    print("Verificando %d layouts contra duckencoder.py\n" % len(LAYOUTS))
    for lang in LAYOUTS:
        langProp = read_resource_latin1(os.path.join(duck_dir, "resources", lang + ".properties"))
        ours = json.load(open(os.path.join(web_dir, "layouts", lang + ".json"), encoding="utf-8"))
        fails = []
        quirks = []
        checked = 0
        for cp in range(0x20, 0x100):
            checked += 1
            o = oracle_pair(DE, cp, keyProp, langProp)
            mine = ours.get(str(cp))
            if o is None:
                if mine is not None:
                    fails.append((cp, "duckencoder omite, nosotros tenemos %r" % (mine,)))
                continue
            okey, omod, concat = o
            if mine is None:
                fails.append((cp, "nosotros omitimos, duckencoder da (%02X,%02X)" % (okey, omod)))
                continue
            if [okey, omod] != mine:
                fails.append((cp, "oráculo (%02X,%02X) != nuestro (%02X,%02X)"
                              % (okey, omod, mine[0], mine[1])))
            elif concat:
                quirks.append((cp, "%02X%02X" % (okey, omod)))
        total_checked += checked
        total_fail += len(fails)
        total_quirk += len(quirks)
        status = "OK" if not fails else "FALLA"
        print("  %-3s %-5s  %3d chars con entrada, %3d coinciden%s"
              % (lang, status,
                 sum(1 for cp in range(0x20, 0x100) if str(cp) in ours),
                 sum(1 for cp in range(0x20, 0x100) if str(cp) in ours) - len(fails),
                 ("  [%d concat-quirk OR-colapsados]" % len(quirks)) if quirks else ""))
        for cp, m in fails:
            print("      FALLA U+%04X %r : %s" % (cp, chr(cp), m))
        for cp, tok in quirks:
            print("      quirk U+%04X %r : duckencoder escribe 2 bytes de mod; token HID = %s" % (cp, chr(cp), tok))

    print("\nResumen: %d codepoints*layout comprobados, %d fallos, %d concat-quirks (no son fallos)."
          % (total_checked, total_fail, total_quirk))
    sys.exit(1 if total_fail else 0)


if __name__ == "__main__":
    main()
