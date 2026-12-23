"""Assemble one offline HTML file from reviewed local frontend resources."""
import base64
import json
import re
from assets import DIST,WEB,ROOT,digest

def text(name):
    return (WEB/name).read_text(encoding="utf-8")

def packed(name):
    return base64.b64encode((WEB/name).read_bytes()).decode("ascii")

def component(name,exports):
    source=re.sub(r"^import .*$","",text(name),flags=re.MULTILINE).replace("export ","")
    return f"const {{{exports}}}=(()=>{{\n{source}\nreturn {{{exports}}};\n}})();\n"

def portable():
    html=text("index.html")
    styles="\n".join(text(name) for name in ["device.css","app-layout.css","shell.css"])
    html=re.sub(r'  <link rel="(?:manifest|stylesheet)".*\n','',html)
    html=html.replace('href="arc.svg"','href="data:image/svg+xml;base64,'+packed("arc.svg")+'"')
    html=html.replace("</head>","  <style>"+styles+"</style>\n</head>")
    worker=text("worker.js").replace("importScripts('bridge.js');",text("bridge.js"))
    table={n:packed(n) for n in ("giac/giac.wasm","firmware.wasm")}
    reader=('const payload='+json.dumps(table)+';\n'+
            'const file=async name=>{const text=atob(payload[name]);delete payload[name];'
            'const out=new Uint8Array(text.length);'
            'for(let i=0;i<text.length;i++)out[i]=text.charCodeAt(i);return out.buffer;};')
    worker=re.sub(r"const file = async path=>\{.*?\n\};",lambda _:reader,worker,count=1,flags=re.S)
    worker=worker.replace("importScripts('giac/giac.js');",text("giac/giac.js"))
    start="const workerURL=URL.createObjectURL(new Blob(["+json.dumps(worker)+"],{type:'text/javascript'}));\n"
    script=start+"".join(component(name,exports) for name,exports in [
        ("ui.js","el,span,button,svg,icon"),("templates.js","templateIcon"),
        ("keypad.js","keypad"),("app-layout.js","appLayout"),("screen.js","screen")])
    main=re.sub(r"^import .*$","",text("main.js"),flags=re.MULTILINE)
    script+=main.replace("new Worker('worker.js')","new Worker(workerURL)").split("if('serviceWorker' in navigator")[0]
    notices="\n".join(p.read_text(encoding="utf-8") for p in sorted((WEB/"licenses").glob("*.txt")))
    notices+="\n"+(ROOT/"LICENSE").read_text(encoding="utf-8")
    script+="\nconst notices="+json.dumps(notices,ensure_ascii=False)+";\n"
    script=re.sub("</script",r"<\\/script",script,flags=re.I)
    html=html.replace('<script type="module" src="main.js"></script>','<script type="module">\n'+script+"\n</script>")
    DIST.mkdir(exist_ok=True)
    out=DIST/"Arc-Lite-v0.0.7.html"
    out.write_text(html,encoding="utf-8",newline="\n")
    print(out,out.stat().st_size,digest(out))
if __name__=="__main__":
    portable()
