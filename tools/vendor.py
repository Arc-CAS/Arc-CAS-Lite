"""Create the pinned, build-only KhiCAS subset, without any calculator images."""
import gzip
import tarfile
import io
from assets import FIRMWARE,fetch,digest
from arm import UNITS

def subset():
    dest=FIRMWARE/"vendor"
    dest.mkdir(exist_ok=True)
    keep={name+".cc" for name in UNITS+["kadd","kdisplay"]}
    keep.update(["stdstream","Makefile.ab","gmpfr/lib/libgmp.a","gmpfr/lib/libmpfr.a","gmpfr/lib/libmpfi.a"])
    output=dest/"khib-source.tgz"
    with tarfile.open(fetch("khib.tgz")) as src, output.open("wb") as file, \
         gzip.GzipFile(filename="",fileobj=file,mode="wb",mtime=0) as compressed, \
         tarfile.open(fileobj=compressed,mode="w") as tar:
        for member in sorted(src.getmembers(),key=lambda m:m.name):
            name=member.name.removeprefix("khib/")
            if not member.isfile() or not (name in keep or name.endswith((".h",".hpp",".hh"))):
                continue
            with src.extractfile(member) as content:
                data=content.read()
            meta=tarfile.TarInfo(member.name)
            meta.size=len(data)
            tar.addfile(meta,io.BytesIO(data))
    print(output.name,output.stat().st_size,digest(output))

if __name__=="__main__":
    subset()
