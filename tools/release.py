"""Local release bundle. Does not flash devices, upload files or sign software."""
import json
import re
import subprocess
import sys
from zipfile import ZipFile,ZIP_DEFLATED
from assets import ROOT, DIST, WEB, BUILD, FIRMWARE, digest
from web import pack,portable,stamp_worker,giac,store_file

def run(*args):
    subprocess.run(args,check=True,cwd=ROOT)

def verify():
    version=json.loads((ROOT/"package.json").read_bytes())["version"]
    if version!="0.0.7": raise SystemExit("请核对发行版本")
    if f'Version[] = "{version}"' not in (FIRMWARE/"core/base.hpp").read_text(encoding="utf-8"):
        raise SystemExit("固件版本不一致")
    for path in [ROOT/"README.md",*(ROOT/"docs").glob("*.md")]:
        body=path.read_text(encoding="utf-8")
        if "v"+version not in body: raise SystemExit("版本缺失 "+path.name)
        prose=re.sub(r"```.*?```","",body,flags=re.S)
        for link in re.findall(r"\[[^\]\n]+\]\(([^)]+)\)",prose):
            if link.startswith("https://") or link.startswith("http://") or link.startswith("#"):continue
            if not (path.parent/link.split("#")[0]).is_file(): raise SystemExit("本地链接失效 "+link)
    giac()
    run(sys.executable,"-B","-X","utf8","tests/images.py")
    run(sys.executable,"-B","-X","utf8","tests/arm_check.py")
    run("node","--test","--test-isolation=none","--test-reporter=spec",*sorted(str(p) for p in (ROOT/"tests").glob("*.test.mjs")))
    if digest(BUILD/"firmware.wasm")!=digest(WEB/"firmware.wasm"): raise SystemExit("WebAssembly 与本机构建不一致")

def source_archive(path):
    # Explicit project inputs. Never ship .git, local builds, SDKs or test caches.
    files=[ROOT/name for name in ("README.md","LICENSE","AGENTS.md",".codex/agents/arc_guard.toml",
                                 ".gitattributes",".gitignore","start.bat","start.sh","package.json")]
    for folder in ("docs","tools","tests","firmware","frontends"):
        files.extend(p for p in (ROOT/folder).rglob("*") if p.is_file() and not p.is_symlink()
                     and "__pycache__" not in p.parts and p.suffix not in (".pyc",".log",".tmp"))
    with ZipFile(path,"w") as out:
        for item in sorted(files):
            store_file(out,item,item.relative_to(ROOT))
    with ZipFile(path) as check:
        assert not check.testzip()
        assert "firmware/vendor/khib-source.tgz" in check.namelist()
        assert "frontends/web/giac/giac.wasm" in check.namelist()

def bundle():
    DIST.mkdir(exist_ok=True)
    stamp_worker()
    pack()
    portable()
    name="Arc-Lite-v0.0.7"
    board=[DIST/(name+"-boot.bin"),DIST/(name+"-seed2.bin"),DIST/"Arc-Seed2-IS25LP064A.stldr"]
    archive=DIST/(name+"-firmware.zip")
    with ZipFile(archive,"w",compression=ZIP_DEFLATED,compresslevel=9) as z:
        for item in board: store_file(z,item,item.name)
        for path in ("README.md","LICENSE","docs/HARDWARE.md","docs/DEVELOP.md","docs/PLUGINS.md","docs/STRUCTURE.md"):
            store_file(z,ROOT/path,path)
        for folder in (ROOT/"docs/images",FIRMWARE/"licenses",WEB/"licenses"):
            for entry in sorted(folder.glob("*")):
                if entry.is_file():store_file(z,entry,entry.relative_to(ROOT))
    with ZipFile(archive) as z:
        assert not z.testzip()
    webzip=DIST/(name+"-web.zip")
    with ZipFile(webzip) as z:
        assert not z.testzip()
        for required in ("index.html","sw.js","worker.js","firmware.wasm","giac/giac.wasm","giac/giac.js"):
            assert z.read(required)==(WEB/required).read_bytes()
    source=DIST/(name+"-source.zip")
    source_archive(source)
    files=[*board,archive,webzip,DIST/(name+".html"),source]
    lines=[]
    for path in files:
        checksum=digest(path)
        lines.append(checksum+"  "+path.name+"\n")
        print(path.name,path.stat().st_size,checksum)
    (DIST/"SHA256SUMS.txt").write_text("".join(lines),encoding="ascii",newline="\n")

if __name__=="__main__":
    verify()
    bundle()
