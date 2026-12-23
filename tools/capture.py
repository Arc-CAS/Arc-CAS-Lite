"""Convert the target's RGB565 buffers to lossless PNG without dependencies."""
from pathlib import Path
import struct
import zlib

def chunk(tag, payload):
    return struct.pack(">I",len(payload))+tag+payload+struct.pack(">I",zlib.crc32(tag+payload))

def png(buffers, cols):
    w,h=320,240
    rows=(len(buffers)+cols-1)//cols
    data=bytearray()
    for y in range(rows*h):
        data.append(0)
        for col in range(cols):
            index=(y//h)*cols+col
            if index>=len(buffers):
                data.extend(bytes(w*3))
                continue
            row=struct.unpack_from("<320H",buffers[index],(y%h)*w*2)
            for pixel in row: data.extend(((pixel>>11)*255//31,((pixel>>5)&63)*255//63,(pixel&31)*255//31))
    size=struct.pack(">IIBBBBB",cols*w,rows*h,8,2,0,0,0)
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",size)+chunk(b"IDAT",zlib.compress(data,9))+chunk(b"IEND",b""))

if __name__=="__main__":
    folder=Path("build/mps2")
    names="home cas records result fraction integral derivative summation templates guide catalog variables indices settings choices precision constants constants-focus plot intersection stats chart".split()
    captures=[(folder/(name+".rgb")).read_bytes() for name in names]
    for buf in captures: assert len(buf)==320*240*2 and len(set(buf))>8
    Path("build/preview.png").write_bytes(png(captures,2))
