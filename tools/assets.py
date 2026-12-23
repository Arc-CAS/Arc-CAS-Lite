"""Pinned upstream archives. Only read data and extract named regular files."""
from pathlib import Path
import hashlib
import os
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / ".cache"
BUILD = ROOT / "build"
FIRMWARE = ROOT / "firmware"
WEB = ROOT / "frontends/web"
DIST = ROOT / "dist"
UGA = "https://www-fourier.univ-grenoble-alpes.fr/~parisse/"
PINNED_SUBSET = "1c8adb5e04c522b7b60ae1ab0c606b53c2aea6ff4330dab5acd5a8caa17b16b7"
FILES = {
    "khib.tgz": (UGA + "numworks/khib.tgz", "e10280b880e80aebb339be0cbfc93284080740b888dd72c57cf4ac54ee21e512"),
    "giacwasm.js": (UGA + "giac/giacwasm.js", "96cbb37bfe1060ffd9a56f72ab1cc61cf2400577ca9bb13e0992e03f603da378"),
    "unifont.hex.gz": ("https://unifoundry.com/pub/unifont/unifont-16.0.04/font-builds/unifont-16.0.04.hex.gz",
                       "f9c8c7802453f47be02677176aeac2342ee96d354fad7a26cedcce48e68e1d9f")
}

def digest(file):
    with file.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def fetch(name):
    CACHE.mkdir(exist_ok=True)
    path = CACHE / name
    url, expected = FILES[name]
    if name == "unifont.hex.gz":
        bundled = FIRMWARE / "vendor/unifont-16.0.04.hex.gz"
        if bundled.is_file(): path = bundled
    if not path.is_file():
        if os.environ.get("ARC_OFFLINE"):
            raise SystemExit(f"缺少离线资源 {name}，请放入 .cache/")
        part = CACHE / (name + ".part")
        subprocess.run(["curl", "--fail", "-sSL", "--retry", "3", "--connect-timeout", "30",
                        "--max-time", "1800", "--output", str(part), url], check=True)
        if digest(part) != expected:
            raise SystemExit(f"{url} 内容变化，已停止。请核对上游版本并更新锁定值。")
        part.replace(path)
    if digest(path) != expected:
        raise SystemExit(f"{name} 校验失败，请核对 .cache/ 内文件来源")
    return path

def extract_giac():
    archive = FIRMWARE / "vendor/khib-source.tgz"
    if not archive.is_file(): archive = fetch("khib.tgz")
    signature = digest(archive)
    if signature not in (PINNED_SUBSET, FILES["khib.tgz"][1]):
        raise SystemExit("KhiCAS 源码校验失败")
    dst = BUILD / "upstream"
    home = dst / "khib"
    stamp = home / "arc-version"
    signature += ":" + digest(Path(__file__))
    if stamp.exists() and stamp.read_text() == signature:
        return home
    with tarfile.open(archive) as tar:
        for member in tar:
            path = Path(member.name)
            if not member.isfile() or not path.parts or path.parts[0] != "khib":
                continue
            if path.suffix not in (".cc", ".h", ".hpp", ".hh", ".c") and path.name not in (
                    "stdstream", "libgmp.a", "libmpfr.a", "libmpfi.a", "Makefile.ab"):
                continue
            target = (dst / path).resolve()
            if not target.is_relative_to(home.resolve()):
                raise SystemExit("上游归档路径无效")
            target.parent.mkdir(parents=True, exist_ok=True)
            with tar.extractfile(member) as src:
                target.write_bytes(src.read())
    # OS services unavailable on a Cortex-M7. Keep upstream algorithms intact.
    config = home / "config.h"
    with config.open("a", encoding="ascii") as out:
        out.write("""
#undef ENABLE_NLS
#undef HAVE_PWD_H
#undef HAVE_TOMMATH_H
#define HAVE_ALLOCA_H 1
#define HAVE_NO_PWD_H 1
#define HAVE_NO_GETTEXT 1
#define HAVE_NO_SYS_RESOURCE_WAIT_H 1
""")
    # Select the regular Giac double formatter instead of the foreign
    # shell's fixed nine significant digits. No CAS algorithm is changed.
    src = home / "gen.cc"
    text = src.read_bytes()
    marker = b"string print_DOUBLE_(double d,GIAC_CONTEXT){\n#if defined KHICAS && !defined NSPIRE_NEWLIB"
    if text.count(marker) != 1:
        raise SystemExit("无法定位 Giac 的设备显示选项")
    src.write_bytes(text.replace(marker,marker.split(b"\n")[0]+b"\n#if 0 // Arc uses the upstream general formatter"))
    # The upstream calculator caps each serialized packet at 3996 bytes.
    # A 160-row sheet may legitimately create a larger packet. Reserve
    # room within the checked 512 KiB stack for the full protocol-1 limit.
    lexer = home / "input_lexer.cc"
    original = lexer.read_bytes()
    if original.count(b"char lexer_string[4096];") != 1:
        raise SystemExit("无法定位 Giac 解析缓冲容量")
    lexer.write_bytes(original.replace(b"char lexer_string[4096];", b"char lexer_string[65536+256];"))
    stamp.write_text(signature)
    return home
