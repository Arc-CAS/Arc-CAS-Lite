"""Build the optional WebAssembly host. No npm dependencies or server-side CAS."""
import base64
import hashlib
import re
from portable import portable
import os
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile
from assets import ROOT, CACHE, BUILD, FIRMWARE, WEB, DIST, digest, fetch

def compile_wasm():
    exe = os.environ.get("ZIG",shutil.which("zig"))
    if not exe:
        exe = next((x for x in CACHE.glob("zig-*/*") if x.name in ("zig.exe","zig")),None)
    if not exe:
        raise SystemExit("请提供 Zig 0.13.0，见 docs/DEVELOP.md")
    env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(CACHE/"zig-global"), ZIG_LOCAL_CACHE_DIR=str(CACHE/"zig-local"))
    files = sorted((FIRMWARE/"core").glob("*.cpp"))+[FIRMWARE/"platform/wasm.cpp"]
    BUILD.mkdir(exist_ok=True)
    out = BUILD/"firmware.wasm"
    # Zig 0.13's default wasm libc++ build includes pthread-only translation
    # units. Link just the standard runtime used by this single-threaded core.
    lib = Path(exe).resolve().parent/"lib"/"libcxx"
    files += [lib/"src"/(unit+".cpp") for unit in
              ("string","vector","new","new_handler","new_helpers","verbose_abort")]
    cmd = [str(exe),"cc","-target","wasm32-wasi","-std=c++20","-Os","-DNDEBUG","-fno-exceptions",
           "-nostdlib++","-I",str(lib/"include"),"-I",str(lib.parent/"libcxxabi/include"),
           "-D_LIBCPP_HAS_MUSL_LIBC","-D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS","-D_LIBCPP_HAS_NO_THREADS",
           "-D_LIBCPP_PSTL_CPU_BACKEND_SERIAL","-D_LIBCPP_ABI_VERSION=1","-D_LIBCPP_ABI_NAMESPACE=__1",
           "-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS","-D_LIBCPP_BUILDING_LIBRARY",
           "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE",
           "-fno-rtti","-fno-threadsafe-statics","-fvisibility=hidden","-mexec-model=reactor",
           "-Wl,-z,stack-size=524288","-Wl,--strip-all","-I"+str(FIRMWARE/"core"),
           "-o",str(out),*map(str,files)]
    subprocess.run(cmd,env=env,check=True)
    print("firmware.wasm",out.stat().st_size,digest(out),flush=True)
    WEB.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(out,WEB/out.name)

STOCK="5313f3078993084d8d59e4c0da5b49d42a88f1afd61822d7ed2c01f1f171828e"
COMPACT="f1d65709bf53048f2d4d32f29f2dee6aa4c0b5ad79d3d22f683cdbfb0a3ac389"

def memory_profile(binary):
    # The locked Emscripten binary imports a non-growing memory. Change only
    # the min/max page count in that import. Same LEB128 length, no relocation,
    # no change to code or math data. The matching loader option is in worker.js.
    declaration=b"\x03env\x06memory\x02\x01"
    old=declaration+b"\x80\x20\x80\x20"  # 4096 x 64 KiB
    new=declaration+b"\x80\x08\x80\x08"  # 1024 x 64 KiB
    if hashlib.sha256(binary).hexdigest()!=STOCK or binary.count(old)!=1:
        raise SystemExit("Giac Wasm 上游输入不匹配")
    compact=binary.replace(old,new)
    if hashlib.sha256(compact).hexdigest()!=COMPACT:
        raise SystemExit("Giac Wasm 内存配置校验失败")
    return compact

def wrap_loader(loader):
    return b"self.ArcGiac=function(Module){\n"+loader+b"\n};\n"

def giac():
    dst = WEB/"giac"
    if (dst/"giac.js").is_file() and (dst/"giac.wasm").is_file():
        if digest(dst/"giac.js")=="722d220488e0c61ff59861c4c2a0ab1c6156f413b52f08e3a52ced7dc9544bb9":
            (dst/"giac.js").write_bytes(wrap_loader((dst/"giac.js").read_bytes()))
        if (digest(dst/"giac.js")=="93f6374251966f27c03b169789a2f18b9db80614a3d0eb08ead7db29fec224e0"
            and digest(dst/"giac.wasm") in (STOCK, COMPACT)):
            if digest(dst/"giac.wasm")==STOCK:
                (dst/"giac.wasm").write_bytes(memory_profile((dst/"giac.wasm").read_bytes()))
            print("Giac pinned loader and Wasm verified")
            return
        raise SystemExit("本地 Giac 与锁定版本不符，请先核对受版本控制的文件")
    upstream = fetch("giacwasm.js")
    text = upstream.read_bytes()
    # The official Emscripten artifact is single-file. Split out its unmodified
    # WASM bytes, so browser caches need not keep a 19MB Base64 program string.
    mark = b'wasmBinaryFile="data:application/octet-stream;base64,'
    start = text.index(mark)
    end = text.index(b'"',start+len(mark))
    binary = base64.b64decode(text[start+len(mark):end],validate=True)
    if binary[:4] != b'\0asm':
        raise SystemExit("invalid Giac binary")
    loader = text[:start] + b'wasmBinaryFile="giac.wasm' + text[end:]
    dst.mkdir(exist_ok=True)
    (dst/"giac.wasm").write_bytes(memory_profile(binary))
    (dst/"giac.js").write_bytes(wrap_loader(loader))
    print("giac.wasm",len(binary),digest(dst/"giac.wasm"))

def stamp_worker():
    manifest = WEB/"sw.js"
    version = hashlib.sha256()
    for file in sorted(WEB.rglob("*")):
        if not file.is_file() or file==manifest: continue
        version.update(file.relative_to(WEB).as_posix().encode())
        version.update(file.read_bytes().replace(b"\r\n",b"\n") if file.suffix!=".wasm" else file.read_bytes())
    worker=manifest.read_text(encoding="utf-8")
    worker=re.sub("const bucket='[^']+';", "const bucket='arc-lite-0.0.7-"+version.hexdigest()[:12]+"';",worker)
    manifest.write_text(worker,encoding="utf-8",newline="\n")

def store_file(archive,file,name):
    info=zipfile.ZipInfo(Path(name).as_posix(),date_time=(2026,12,23,0,0,0))
    info.create_system=3
    info.external_attr=(0o100755 if file.name=="start.sh" else 0o100644)<<16
    archive.writestr(info,file.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)

def pack():
    DIST.mkdir(exist_ok=True)
    name = DIST/"Arc-Lite-v0.0.7-web.zip"
    with zipfile.ZipFile(name,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as archive:
        for item in sorted(WEB.rglob("*")):
            if item.is_file(): store_file(archive,item,item.relative_to(WEB))
        store_file(archive,ROOT/"LICENSE","LICENSE")
    print(name, name.stat().st_size, digest(name))

if __name__=="__main__":
    os.chdir(ROOT)
    if "pack" not in sys.argv:
        giac()
        compile_wasm()
    stamp_worker()
    if "build" not in sys.argv:
        pack()
        portable()
