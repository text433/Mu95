"""Post-build: the legacy GL emulation writes 'precision mediump float' into its fragment shaders.
On phones mediump is 16-bit, so large texture coordinates lose precision and textures smear into
stripes. Switch those shaders to highp (every WebGL phone GPU has it)."""
import sys
p = sys.argv[1]
s = open(p, encoding="utf-8").read()
old = '["precision mediump float;",'
n = s.count(old)
s = s.replace(old, '["precision highp float;",')
open(p, "w", encoding="utf-8").write(s)
print(f"highp.py: {n} shader header(s) changed")
