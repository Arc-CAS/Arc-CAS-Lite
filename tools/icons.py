"""Rasterize the project's own two-stroke app emblem, standard library only."""
import struct
import zlib
from assets import WEB
from capture import chunk

def icon(width):
    grid=width*3
    scale=grid/64
    mask=bytearray(grid*grid)
    def dot(x,y,r,value):
        x,y,r=x*scale,y*scale,r*scale
        for j in range(max(0,int(y-r)),min(grid,int(y+r)+1)):
            dx=int(max(0,r*r-(j-y)**2)**0.5)
            start=j*grid+max(0,int(x-dx))
            end=j*grid+min(grid,int(x+dx)+1)
            mask[start:end]=bytes([value])*(end-start)
    offset=17
    for y in range(grid):
        dy=max(0,offset-min(y,grid-1-y)/scale)
        cut=int((offset-(offset**2-dy**2)**.5)*scale)
        mask[y*grid+cut:(y+1)*grid-cut]=bytes([1])*(grid-cut*2)
    for p in (((9,36),(19,36),(23,11),(34,11)),((34,11),(46,11),(31,53),(43,53)),
              ((43,53),(51,53),(52,36),(55,27)),((11,48),(22,37),(32,31),(50,27))):
        for i in range(width+1):
            t=i/width
            coeff=((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3)
            x,y=[sum(c*xy[j] for c,xy in zip(coeff,p)) for j in range(2)]
            dot(x,y,2.7,2)
    raw=bytearray()
    for row in range(width):
        raw.append(0)
        for col in range(width):
            idx=3*row*grid+3*col
            values=[mask[idx+i*grid+j] for i in range(3) for j in range(3)]
            alpha=9-values.count(0)
            w=values.count(2)
            raw.extend(c+(255-c)*w//max(1,alpha) for c in (103,88,236))
            raw.append(alpha*255//9)
    header=struct.pack(">IIBBBBB",width,width,8,6,0,0,0)
    (WEB/f"arc-{width}.png").write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",header)+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

if __name__=="__main__":
    for size in (192,512): icon(size)
