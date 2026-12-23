"""Execute the full Cortex-M7 test binary and assert every catalogue result."""
from pathlib import Path
import sys
import json
import re
import shutil
import os
import subprocess
import math
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from assets import ROOT, BUILD, CACHE

def start():
    executable=os.environ.get("QEMU_ARM",shutil.which("qemu-system-arm"))
    if not executable:
        executable=next(CACHE.glob("xpack-qemu-arm-*/bin/qemu-system-arm.exe"),None)
    if not executable:
        raise SystemExit("请安装带 mps2-an500 的 QEMU，或通过 QEMU_ARM 指定可执行文件")
    cmd=[str(executable),"-M","mps2-an500","-display","none","-monitor","none","-serial","none",
         "-semihosting-config","enable=on,target=native","-kernel","build/mps2/mps2.elf"]
    result=subprocess.run(cmd,capture_output=True,timeout=120,cwd=ROOT)
    output=(result.stdout+result.stderr).decode("utf-8",errors="replace").replace("\r","")
    (BUILD/"m7.log").write_text(output,encoding="utf-8")
    print(output[-700:] if result.returncode else "Cortex-M7 test returned normally")
    assert result.returncode==0 and "FAULT" not in output and "END\n" in output
    assert "OVERFLOW" not in output and "FAILED" not in output
    return output.splitlines()

def check(lines):
    assert lines[0]=="Arc Cortex-M7"
    spec=json.loads(subprocess.check_output(["node","--input-type=module","-e",
        "import {expected,tasks} from './tests/cases.mjs';console.log(JSON.stringify(tasks.map(({source},i)=>[source,expected[i]?.source||expected[i]])))"],cwd=ROOT))
    assert len(spec)==81
    for line,(source,want) in zip(lines[1:82],spec,strict=True):
        prefix=source+" = "
        assert line.startswith(prefix),line
        got=line[len(prefix):]
        if want.startswith("^"): assert re.match(want,got),(source,got,want)
        else: assert want==got,(source,got,want)
    for check in [
        "Display projection OK", "160 rows + weights OK", "nsolve(x^3-x-2,x,1) = 1.5213797068045675696040808322544",
        "0.1+0.2 = 3/10", "a:=x^2 = x^2","diff(a,x) = 2*x","a-x^2 = 0",
        "solve(a=4,x) = [2]","solve(a=4,x) = [-2,2]","f(3) = 10","f'(3) = 6",
        "sqrt(-1) = 结果含虚数，可在设置中选择复数域","1/0 = 除数不能为零",
        "phys(c) = 299792458","phys(NA) = 602214076000000000000000","matrix([1,2;3,4]) = [[1,2],[3,4]]",
        "int(1/x,x,-1,1) = 积分发散或未能确认收敛","int(1/sqrt(x),x,0,1) = 2",
        "root(-27,3) = -3","solve(x/x=1,x) = [x<0,x>0]","solve(sqrt(x)^2=x,x) = [x>=0]",
        "solve(ln(x)=ln(x),x) = [x>0]","f(-3) = 3","g(0) = 结果无定义，请检查除数和定义域",
        "solve(x=0,x) = []","solve(sin(x)=0,x) = [n_0*pi]","solve(x!=0,x) = [x<0,x>0]"
    ]:
        assert check in lines,check
    x=float(lines[lines.index("plot ok")+1])
    assert abs(math.sin(x)-(x+2))<1e-10
    for i,expected in enumerate(["平均值=5/2","平均值=6","总体协方差=5/2","a=1 b=2",
        "a=1 b=2 c=0","a=1 b=2 c=0 d=0","a=2.65521951675","a=2.23606797749",
        "a=2.96092047319","a=379/39 b=-464/65"]):
        assert any(line.startswith(str(i)+": ") and expected in line for line in lines),expected
    for name,capacity in [("Stack",512*1024),("Heap",8*1024*1024)]:
        value=int(next(line.split(" = ")[1] for line in lines if line.startswith(name+" high-water")))
        assert 0<value<capacity, (name,value)
        print(name,"high-water",value,"/",capacity)
    print("81 catalogue cases, session, domain, graph and 10 statistics reports passed")

if __name__=="__main__":
    os.chdir(ROOT)
    check(start())
    subprocess.run([sys.executable,"-B","tools/capture.py"],check=True)
    print("22 displays captured in build/preview.png")
