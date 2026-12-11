import sys
src, out = sys.argv[1], sys.argv[2]
def arr(name, path):
    d = open(path, 'rb').read(); L = [f'static const unsigned char {name}[] = {{']
    for i in range(0, len(d), 40): L.append(','.join(str(x) for x in d[i:i + 40]) + ',')
    L.append('};'); L.append(f'static const int {name}Size = {len(d)};'); return '\n'.join(L)
open(out, 'w').write('// NAPIERDALATOR - Eltronus: grafika (render proceduralny, autor: Ron Cyanide / FEKALIA DIABLA). Plik generowany - nie edytowac recznie.\n#pragma once\nnamespace eltgfx\n{\n' + arr('bgJpg', src + '/eltronus_bg.jpg') + '\n' + arr('knobPng', src + '/eltronus_knob.png') + '\n}\n')
