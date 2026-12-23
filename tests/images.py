"""Inspect release binaries without connecting to a target or programming Flash."""
from pathlib import Path
import struct
import sys
import subprocess
import re
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from arm import tool
from assets import DIST,BUILD

def validate_app(data):
    if not 80<=len(data)<=0x7c0000 or len(data)%4:
        raise ValueError("应用区大小")
    magic,size,total,inv,sp,pc=struct.unpack_from("<4sIIIII",data)
    if magic!=b"ARC7" or size!=len(data)-16 or inv!=size^0xffffffff:
        raise ValueError("应用头")
    if not sp==0x24080000 or not pc&1 or not 0xc0000000<=pc<0xc0000000+size:
        raise ValueError("入口向量")
    if (sum(x[0] for x in struct.iter_unpack("<I",memoryview(data)[16:]))&0xffffffff)!=total:
        raise ValueError("负载传输错误")

def verify():
    boot=(DIST/"Arc-Lite-v0.0.7-boot.bin").read_bytes()
    assert 16<len(boot)<=128*1024
    sp,pc=struct.unpack_from("<II",boot)
    assert sp==0x20020000 and pc&1 and 0x08000000<=pc<0x08000000+len(boot)
    data=(DIST/"Arc-Lite-v0.0.7-seed2.bin").read_bytes()
    validate_app(data)
    for n in (0,4,12,16,20,len(data)-1):
        damaged=bytearray(data)
        damaged[n]^=1
        try: validate_app(damaged)
        except ValueError: continue
        raise AssertionError("损坏镜像未被拒绝")
    loader=DIST/"Arc-Seed2-IS25LP064A.stldr"
    output=subprocess.check_output([tool("nm"),"-g",str(loader)],text=True)
    for symbol in ["Init","Write","Read","SectorErase","StorageInfo"]:
        assert re.search(r"\b"+symbol+r"$",output,re.M),symbol
    assert "MassErase" not in output
    info=loader.read_bytes()
    start=info.index(b"Arc Lite - Daisy Seed2 DFM")
    record=struct.unpack_from("<H2xIIIB3xII",info,start+100)
    assert record==(7,0x90040000,0x7c0000,256,255,124,65536),record
    for name in ("seed2","boot"):
        elf=BUILD/"seed2"/(name+".elf")
        assert not subprocess.check_output([tool("nm"),"-u",str(elf)],text=True).strip()
    print("BOOT",len(boot),"bytes | APP",len(data),"bytes | FLASH",round(100*len(data)/0x7c0000,2),"%")
    print("镜像向量、加和、分区、加载器接口、六次损坏注入通过。未执行实板读写。")

if __name__=="__main__":
    verify()
