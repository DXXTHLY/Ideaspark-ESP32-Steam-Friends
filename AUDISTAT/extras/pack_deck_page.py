# Packs extras/deck_page.html (the button editor) into ../deck_page.h, gzipped.
# The board sends it as it is and the browser unpacks it, which saves about 20 KB
# of program space. Run it after changing deck_page.html:  python extras/pack_deck_page.py
import gzip, os
here = os.path.dirname(os.path.abspath(__file__))
html = open(os.path.join(here, "deck_page.html"), "rb").read()
gz = gzip.compress(html, 9, mtime=0)
rows = [", ".join("0x%02x" % b for b in gz[i:i + 20]) for i in range(0, len(gz), 20)]
with open(os.path.join(here, "..", "deck_page.h"), "w", newline="\n") as f:
    f.write("// deck_page.h - the button editor at http://audistat.local/deck, gzipped.\n")
    f.write("// Made by extras/pack_deck_page.py from extras/deck_page.html (%d bytes). Edit that, then run the script.\n" % len(html))
    f.write("#pragma once\n#include <Arduino.h>\n\n")
    f.write("static const uint8_t DECK_PAGE_GZ[] PROGMEM = {\n  " + ",\n  ".join(rows) + "\n};\n")
print("deck_page.h: %d bytes -> %d gzipped" % (len(html), len(gz)))
