"""Generate the reviewed selector witnesses from a retained code capture."""
from pathlib import Path
import argparse,hashlib
p=argparse.ArgumentParser()
p.add_argument('--capture',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
raw=a.capture.read_bytes()
expected='7a7a887eb7f49d0731030a94963d27d6a8da2043232efeb9e584866cd7ce53ba'
if hashlib.sha256(raw).hexdigest()!=expected: raise ValueError('Unreviewed native capture')
guards=[('UpdateEntry',0x627d90,0x17),('WidgetState',0x627da7,0x37),
        ('TransformContext',0x627f96,0x31),('TransformFields',0x627c70,0x37),
        ('TransformEntry',0x679e30,0x47),('TransformAngle',0x679ea4,0x4a),
        ('TransformStore',0x679eee,0x100),('WidgetBaseLayout',0x85543e,0x2d),
        ('WidgetVisibility',0x8580d0,0x1b)]
out=['// Generated from retained D2R 3.4.95032 / D2RLoader 1.4.1 instructions.',
     '// Capture SHA-256: '+expected,'#pragma once','#include <array>','#include <span>',
     '#include <cstdint>','namespace CharacterRotation::Native {',
     'inline constexpr std::uintptr_t UpdateRva=0x627d90,WidgetVtable=0x1d45608;',
     'constexpr unsigned Nibble(char c) { return c>=\'0\'&&c<=\'9\'?unsigned(c-\'0\'):unsigned(c-\'a\'+10); }',
     'template<std::size_t N> constexpr auto Hex(const char (&s)[N]) {',
     '    std::array<std::uint8_t,(N-1)/2> a{};',
     '    for(std::size_t i=0;i<a.size();++i) a[i]=static_cast<std::uint8_t>((Nibble(s[2*i])<<4)|Nibble(s[2*i+1]));',
     '    return a;','}',
     'struct Guard { std::uintptr_t rva; std::span<const std::uint8_t> bytes; };']
for name,rva,size in guards:
    data=raw[rva-0x1000:rva-0x1000+size]
    assert len(data)==size
    out.append(f'inline constexpr auto {name}=Hex("{data.hex()}");')
out.append('inline constexpr Guard Guards[]{')
out += [f'    {{0x{rva:x},{name}}},' for name,rva,size in guards]
out+=['};','}']
a.output.parent.mkdir(parents=True,exist_ok=True)
a.output.write_text('\n'.join(out)+'\n',encoding='utf-8')
print(f'Generated {len(guards)} native witnesses')
