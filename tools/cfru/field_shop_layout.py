"""Place the PokéTools shop in the field overlay loaded on every map."""

from pathlib import Path
import sys


def field_shop_layout(layout):
    lines = layout.splitlines(keepends=True)
    shop = "\tObject main.nef.p/src_overlay007_shop_menu.c.o\n"
    shop_overlay = lines.index("Overlay overlay7\n")
    lines.pop(lines.index(shop, shop_overlay, lines.index("}\n", shop_overlay)))
    field_overlay = lines.index("Overlay overlay5\n")
    lines.insert(lines.index("}\n", field_overlay), shop)
    return "".join(lines)


if __name__ == "__main__":
    source, output = map(Path, sys.argv[1:])
    output.write_text(field_shop_layout(source.read_text()))
