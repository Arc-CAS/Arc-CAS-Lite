"""Build a read-only 1-bit Chinese/Latin glyph subset, no runtime font parser."""
import gzip
from assets import FIRMWARE,BUILD,fetch

def font():
    chars=set(range(32,127))
    for file in FIRMWARE.rglob("*"):
        if file.suffix in {".hpp",".cpp",".inc"}:
            chars.update(ord(c) for c in file.read_text(encoding="utf-8") if ord(c)>127)
    data=[]
    with gzip.open(fetch("unifont.hex.gz"),"rt",encoding="ascii") as source:
        for line in source:
            cp,raw=line.strip().split(":")
            if int(cp,16) not in chars:continue
            bits=bytes.fromhex(raw)
            if len(bits) not in (16,32):continue
            chars.discard(int(cp,16))
            width=len(bits)//2
            if len(bits)==16:
                bits=bytes(v for n in bits for v in (n,0))
            data.append("{0x"+cp+","+str(width)+",{"+",".join(map(str,bits))+"}},\n")
    if chars: raise SystemExit("缺少字形 "+str(sorted(chars)))
    (BUILD/"glyphs.inc").write_text("".join(data),encoding="ascii")
    print("Glyphs:",len(data),len(data)*36,"bytes")
