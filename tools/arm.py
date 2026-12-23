"""ARM cross build without vendor HAL or a host OS."""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import struct
from font import font
import os
from pathlib import Path
import shutil
import subprocess
import sys
from assets import BUILD, ROOT, FIRMWARE, CACHE, DIST, extract_giac, digest

CPU = "-mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard".split()
COMMON = CPU + ("-std=gnu++17 -Os -ffunction-sections -fdata-sections -fno-threadsafe-statics "
                "-fno-strict-aliasing -fno-exceptions -fno-rtti -fno-use-cxa-atexit -DNDEBUG").split()
GIAC = ("-DHAVE_CONFIG_H -DIN_GIAC -DTIMEOUT -DNO_STDEXCEPT -DGIAC_BINARY_ARCHIVE "
        "-DNO_UNARY_FUNCTION_COMPOSE -DNO_TEMPLATE_MULTGCD -DGIAC_NO_OPTIMIZATIONS "
        "-DSTATIC_BUILTIN_LEXER_FUNCTIONS -DNUMWORKS -DNUMWORKS_SLOTAB -DDEVICE "
        "-frtti -fpermissive -w").split()
UNITS = ("sym2poly gausspol threaded maple ti89 mathml moyal misc permu desolve input_parser "
         "symbolic index modpoly modfactor ezgcd derive solve intg intgab risch lin series subst "
         "vecteur sparse csturm tex global ifactor alg_ext gauss isom help plot plot3d rpn prog "
         "pari cocoa unary usual identificateur gen input_lexer tinymt32 first quater").split()
def tool(suffix):
    prefix = os.environ.get("ARM_PREFIX", "arm-none-eabi-")
    found = shutil.which(prefix + suffix)
    if found: return found
    for folder in CACHE.glob("arm-gnu-toolchain-*/bin"):
        found = shutil.which(str(folder / (prefix + suffix)))
        if found: return found
    raise SystemExit("需要 Arm GNU Toolchain，见 docs/DEVELOP.md")

def compile_all(folder, files, flags, headers):
    folder.mkdir(parents=True, exist_ok=True)
    compiler = tool("g++")
    version = subprocess.check_output([compiler, "-dumpfullversion"])
    key = hashlib.sha256(version + str(flags).encode())
    for header in headers:
        key.update(header.read_bytes())
    def make(source):
        obj = folder / (source.stem + ".o")
        stamp = obj.with_suffix(".sha256")
        tag = hashlib.sha256(key.digest()+source.read_bytes()).hexdigest()
        if obj.exists() and stamp.exists() and stamp.read_text() == tag: return obj
        print("CXX", source.name, flush=True)
        result = subprocess.run([compiler, *flags, "-c", str(source), "-o", str(obj)],
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        obj.with_suffix(".log").write_bytes(result.stdout)
        if result.returncode: return None
        stamp.write_text(tag)
        return obj
    with ThreadPoolExecutor(int(os.environ.get("ARC_JOBS", "6"))) as pool:
        objects = list(pool.map(make, files))
    failed = [s.name for s,o in zip(files, objects) if o is None]
    if failed: raise SystemExit(f"编译失败 {', '.join(failed)}，参阅 {folder}/*.log")
    return objects

def library():
    src = extract_giac()
    directory = BUILD / "giac-arm"
    includes = ["-I"+str(src), "-I"+str(src/"gmpfr/include")]
    # Compact lexer tables also refer to the Logo and sheet builtins. Compile
    # just those upstream definitions, never the foreign OS/shell entry point.
    display = (src/"kdisplay.cc").read_bytes()
    start = display.index(b"  int turtle_speed=0;")
    stop = display.index(b"#endif //BW",start) + len(b"#endif //BW")
    logo = b'#include "giacPCH.h"\n#include "kdisplay.h"\nnamespace giac {\n' + display[start:stop] + b'\n}\n'
    (src/"logo.cc").write_bytes(logo)
    modules = [src/(name+".cc") for name in UNITS+["kadd","logo"]]
    parts = compile_all(directory, modules, COMMON+GIAC+includes, [src/"arc-version"])
    lib = directory / "libgiac.a"
    if not lib.exists() or any(p.stat().st_mtime > lib.stat().st_mtime for p in parts):
        fresh = directory / ("giac-new-"+str(os.getpid())+".a")
        subprocess.run([tool("ar"), "rcs", str(fresh), *map(str,parts)], check=True)
        fresh.replace(lib)
    return [lib]+[src/"gmpfr/lib"/("lib"+k+".a") for k in ("mpfi","mpfr","gmp")]

def link(test):
    libraries = library()
    src = BUILD / "upstream/khib"
    board = FIRMWARE / "board"
    name = "mps2" if test else "seed2"
    folder = BUILD / name
    flags = COMMON + ["-I"+str(FIRMWARE/"core"), "-Wall", "-Wextra", "-fstack-usage"]
    files = sorted((FIRMWARE/"core").glob("*.cpp")) + [board/"startup.cpp"]
    font()
    flags += ["-I"+str(BUILD),"-I"+str(board)]
    files += [board/"raster.cpp",ROOT/"tests/arm.cpp" if test else board/"seed.cpp"]
    headers = sorted((FIRMWARE/"core").glob("*.hpp")) + sorted((FIRMWARE/"data").glob("*.inc"))
    headers += sorted(board.glob("*.hpp")) + [BUILD/"glyphs.inc"]
    user = compile_all(folder,files,flags,headers)
    port = compile_all(folder,[FIRMWARE/"platform/giac.cpp"],flags+GIAC+
                       ["-I"+str(src),"-I"+str(src/"gmpfr/include")],headers+[src/"arc-version"])
    elf = folder/(name+".elf")
    ld = "tests/mps2.ld" if test else "firmware/board/seed.ld"
    cmd = [tool("g++"), *CPU, "-nostartfiles", "-Wl,--gc-sections,--print-memory-usage",
           "-Wl,-Map="+str(elf.with_suffix(".map")), "-T", ld,
           "-o",str(elf), *map(str,user+port), "-Wl,--start-group", *map(str,libraries),
           "-lstdc++","-lm","-lc","-lgcc","-lnosys","-Wl,--end-group"]
    result = subprocess.run(cmd,stderr=subprocess.PIPE)
    (folder/"link.log").write_bytes(result.stderr)
    if result.returncode:
        raise SystemExit("链接失败，见 "+str(folder/"link.log"))
    subprocess.run([tool("size"), str(elf)], check=True)
    if not test:
        DIST.mkdir(exist_ok=True)
        raw = folder/"payload.bin"
        subprocess.run([tool("objcopy"),"-O","binary",str(elf),str(raw)],check=True)
        data = raw.read_bytes()
        data += bytes(-len(data) % 4)
        top,reset = struct.unpack_from("<II",data)
        assert top == 0x24080000 and reset & 1 and 0xc0000000 <= reset < 0xc0000000+len(data)
        assert len(data)+16 <= 0x7c0000
        checksum = sum(word for word, in struct.iter_unpack("<I",data)) & 0xffffffff
        image = DIST/"Arc-Lite-v0.0.7-seed2.bin"
        image.write_bytes(struct.pack("<4sIII",b"ARC7",len(data),checksum,len(data)^0xffffffff)+data)
        print(image.name,image.stat().st_size,digest(image))
        for kind in ("boot","loader"):
            small = folder/(kind+".elf") if kind=="boot" else DIST/"Arc-Seed2-IS25LP064A.stldr"
            subprocess.run([tool("g++"),*COMMON,"-ffreestanding","-nostdlib","-nostartfiles",
                            "-Wall","-Wextra","-T",str(board/(kind+".ld")),str(board/(kind+".cpp")),
                            "-o", str(small)],check=True)
            if kind=="boot":
                subprocess.run([tool("objcopy"),"-O","binary",str(small),
                                str(DIST/"Arc-Lite-v0.0.7-boot.bin")],check=True)
            subprocess.run([tool("size"),str(small)],check=True)
    return elf

if __name__ == "__main__":
    os.chdir(ROOT)
    if "library" in sys.argv: library()
    else: link("test" in sys.argv)
