
'''
Convierte PNG en un array de uint32_t con colores 0xRRGGBB.

Uso: python png2h.py foto.png foto. Necesita Pillow (pip install pillow).
Para dibujarla, convierte cada píxel a RGB565 antes de enviarlo a la pantalla.
'''
import sys
from PIL import Image

altura, anchura = 240, 240

src, nombre = sys.argv[1], sys.argv[2]
img = Image.open(src).convert("RGB").resize((anchura, altura))
datos = []
for r, g, b in img.getdata():
    datos.append((r << 16) | (g << 8) | b)

with open(nombre + ".h", "w") as f:
    f.write(f"static const uint32_t {nombre}[] PROGMEM = {{\n")
    for i in range(0, len(datos), anchura):
        f.write("  " + ", ".join(f"0x{v:06x}" for v in datos[i:i+anchura]) + ",\n")
    f.write("};\n")
