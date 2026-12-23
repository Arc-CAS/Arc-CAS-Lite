import {test} from 'node:test';
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
import {device} from './host.mjs';
import {expected,tasks,constants} from './cases.mjs';

const exact=(d,s)=>{
  const text=d.run(s);
  assert.ok(text.startsWith('='),s+'  '+text);
  return text.slice(1).split('\n')[0];
};
const run=(d,checks)=>{for(const [s,e] of checks) assert.equal(exact(d,s),e,s);};
const bad=(d,checks)=>{for(const s of checks)assert.match(d.run(s),/^!./,s);};

test('81 个运算示例均经 C++ 参数转换和真实 Giac 执行',async t=>{
  const d=await device();
  assert.match(d.giac('version()'),/giac 1\.9/);
  assert.equal(tasks.length,81);assert.equal(expected.length,81);
  for(const [i,item] of tasks.entries()) {
    if(item.name==='conjugate')d.keys('settings','txt:4','txt:2');
    const result=exact(d,item.source),want=expected[i];
    if(want instanceof RegExp) assert.match(result,want,item.label);
    else assert.equal(result,want,item.label);
  }
  assert.ok(d.packets.length>=81);
});

test('精确有理数、幂优先级、数值精度和运算别名',async()=>{
  const d=await device();
  run(d,[
    ['0.1+0.2','3/10'],['0.01+1/3','103/300'],['1/3+1/6','1/2'],['3.5e-2','7/200'],
    ['2^3^2','512'],['-2^2','-4'],['(-2)^2','4'],['2^-3','1/8'],['-2²','-4'],['5!','120'],
    ['2sin(π/3)','sqrt(3)'],['3×4÷8','3/2'],['√8','2*sqrt(2)'],['cbrt(-125)','-5'],
    ['root(-27,3)','-3'],['nthroot(81,4)','3'],['7%3','1'],['nPr(5,3)','60'],['nCr(9,2)','36'],
    ['log10(1000)','3'],['log(32,2)','5'],['ln(e^2)','2'],['piecewise(7,1<3,4)','7'],
    ['min(9,3,12)','3'],['max(9,3,12)','12'],['sign(-4)','-1'],['Abs(-11)','11'],
    ['mean([7,1,3,5])','4'],['median([7,1,3,5])','4'],['variance([1,2,3])','2/3'],
    ['diff(5*x^3,x,2)','30*x'],['int(2*x,x,0,5)','25'],['lim(sin(x)/x,x,0)','1'],
    ['symsum(k,k,1,20)','210'],['product(k,k,1,7)','5040'],['gradient(x*y,[x,y])','[y,x]'],
    ['approx(pi,40)','3.141592653589793238462643383279502884197'],
    ['9007199254740993-9007199254740992','1']
  ]);
  for(let n=2;n<26;++n) {
    assert.equal(exact(d,'('+n+'^2-1)/('+(n-1)+')'),String(n+1));
    assert.equal(exact(d,'diff(x^'+n+',x)-'+n+'*x^'+(n-1)),'0');
    assert.equal(exact(d,'int(x^'+(n-1)+',x,0,1)'),'1/'+n);
  }
});
test('代数方程、定义域、极限、发散与可积间断点',async()=>{
  const d=await device();
  run(d,[['solve(x^2=9,x)','[-3,3]'],['solve(x^2+1=0,x)','[]'],['solve(x=x,x)','ℝ'],
    ['solve(x/x=1,x)','[x<0,x>0]'],['solve(sqrt(x)^2=x,x)','[x>=0]'],['solve(ln(x)=ln(x),x)','[x>0]'],
    ['solve(x^-1=x^-1,x)','[x<0,x>0]'],['solve((x^2-1)/(x-1)=2,x)','[]'],
    ['solve(x^2<4,x)','[((x>-2) and (x<2))]'],['solve(sin(x)=0,x)','[n_0*pi]'],
    ['leftlimit(1/x,x,0)','-inf'],['rightlimit(1/x,x,0)','inf'],
    ['int(1/sqrt(x),x,0,1)','2'],['int(x^2,x,1,-1)','-2/3'],['int((x^2-1)/(x-1),x,0,2)','4']
  ]);
  bad(d,['1/0','0/0','1/(1-1)','ln(0)','sqrt(-1)','limit(1/x,x,0)','int(1/x,x,-1,1)',
    'integrate(tan(x),x,0,pi)','integrate(1/(x-1)^2,x,0,2)','int(1/x,x,0,1)','log(9,1)']);
  assert.match(exact(d,'nsolve(x^3-x-2,x,1)'),/^1\.52137970680456756960408/);
  const n=Number(exact(d,'nsolve(cos(x)=x,x,1)'));
  assert.ok(Math.abs(n-Math.cos(n))<1e-14);
  d.keys('settings','txt:4','txt:2');
  run(d,[['sqrt(-1)','i'],['solve(x^2+1,x)','[i,-i]'],['root(27,3)','3']]);
});
test('保存、清除和绑定变量，六类假设、复合函数与用户函数的定义域',async()=>{
  const d=await device();
  run(d,[['a:=x^2','x^2'],['b:=sqrt(a)','abs(x)'],['f(t):=a*t','t*x^2'],['g(x):=x/x','1']]);
  for(const flag of ['positive','negative','nonnegative','nonzero','integer','real','']) {
    exact(d,flag?'assume(x,'+flag+')':'clear(x)');
    run(d,[['diff(a,x)','2*x'],['a-x^2','0'],['subs(a,x,3)','9'],['integrate(a,x,0,3)','9'],
      ['diff(f(3),x)','6*x'],["f'(4)",'x^2']]);
    const roots=exact(d,'solve(a=4,x)');
    assert.equal(roots,flag==='positive'||flag==='nonnegative'?'[2]':flag==='negative'?'[-2]':'[-2,2]',flag);
    bad(d,['g(0)']);
  }
  run(d,[['x:=7','7'],['diff(x^3,x)','3*x^2'],['diff(a,x)','2*x'],['int(x,x,0,x)','49/2'],
    ['clear(x)','x'],['a:=2','2'],['h(x,y):=a*x+y','2*x+y'],['a:=10','10'],['h(3,2)','8'],
    ['assume(x,positive)','x'],['f(x):=sqrt(x^2)','x'],['f(-3)','3']]);
  const other=await device();assert.equal(exact(other,'a'),'a');
});
test('一二阶微分方程代回验算，弧度、角度、矩阵和逐元素运算',async()=>{
  const d=await device();
  for(const s of ["ode(y''+y=0,y,x)","dsolve(y''(x)+y(x)=0,y(x))","dsolve(diff(y(x),x,2)+y(x)=0,y(x))"]) {
    const right=exact(d,s);
    assert.match(right,/c_0/);assert.match(right,/c_1/);
    assert.equal(d.giac('[normal(diff('+right+',x,2)+('+right+'))]'),'[0]');
  }
  run(d,[["ode(y'=3*y,y,x,5)",'5*exp(3*x)'],["ode(y''+y=0,y,x,1,0)",'cos(x)'],
    ['A:=[1 2;3 4]','[[1,2],[3,4]]'],['det(A)','-2'],["A'",'[[1,3],[2,4]]'],
    ['A.^2','[[1,4],[9,16]]'],['A.*A','[[1,4],[9,16]]'],['A./A','[[1,1],[1,1]]'],
    ['norm(A)','sqrt(30)'],['dot([1,0],[0,1])','0']]);
  d.keys('angle');
  run(d,[['sin(30)','1/2'],['acos(1/2)','60'],['sin(90)','1'],['tan(45)','1'],
    ['simplify(diff(sin(x),x)-pi*cos(x)/180)','0'],['sinh(1)','sinh(1)']]);
});
test('常数独立于变量，46 项均可数值化',async()=>{
  const d=await device();
  assert.equal(constants.length,46);
  assert.equal(new Set(constants.map(c=>c[1])).size,46);
  const table=JSON.parse(readFileSync(new URL('./codata.json',import.meta.url),'utf8'));
  for(const [,key,,,definition,unit] of constants) {
    const output=d.run('phys('+key+')');
    assert.ok(output.startsWith('='),key);
    const value=Number(output.split('\n')[1]||output.slice(1).split('\n')[0]);
    const [,reference,si]=table[key];
    assert.equal(si,unit);
    const known=Number(reference.replace('...',''));
    const tolerance=reference.includes('...')?1e-9:2e-11;
    assert.ok(Number.isFinite(value) && Math.abs(value/known-1)<tolerance,key+' '+value+' '+known);
    if(!reference.includes('...'))assert.equal(Number(definition),known,key);
  }
  run(d,[['c:=2','2'],['phys(c)*c','599584916'],['phys(NA)*phys(e)-phys(F)','0'],
         ['simplify(phys(hbar)*2*pi-phys(h))','0'],['phys(atm)','101325']]);
});
test('反例、容量和失败原子性',async()=>{
  const d=await device();
  exact(d,'v:=7');
  bad(d,['1+','2..3','(1,2)','[1;2,3]','diff(x,2)','int(x,x,1)','solve(x,2)','2+3;4',
    'f(x,x):=x','log(2,0)','assume(a,maybe)','phys(nope)','clear(pi)','2^10001','2^1e5','2^(5000+5001)','eye(13)','1001!',
    'diff(x,x,31)','sum(k,k,0,100001)','('.repeat(40)+'1'+')'.repeat(40),'v:=1/0',
    'nCr(-3,2)','nCr(1/2,1)','nPr(2,4)','factorial(1/2)','mod(0,0)','2%(1-1)',
    'det([1,2,3;4,5,6])','inv([1,2])','trace([1,2;3,4;5,6])','dot([1,2],[3])','cross([1,2],[2,1])',
    'median(3)','mean([[1,2],[3,4]])','std([])','v:=badfunction(3)','sin()','0.1.2','"test"','unknown(1)','pde(x,u,x,y)','A:=[1,2;3]',
    '12345'.repeat(830)]);
  assert.equal(exact(d,'Ans'),'7');
  assert.equal(exact(d,'v'),'7');
});

test('高精度结果带回 Ans、存储和变量时不经过 double',async()=>{
  for(const name of ['Ans','r','M']) {
    const d=await device();
    d.keys('f1');
    const prefix=name==='r'?'r:=':'';
    d.compute(prefix+'nsolve(x^2=2,x,1)');
    if(name==='M') d.keys('memory:add');
    const result=exact(d,name+'^2-2');
    assert.ok(Math.abs(Number(result))<1e-21,result);
  }
});

test('符号式的数值系数可以切换，原式和 Ans 保持精确',async()=>{
  const d=await device();
  d.keys('f1');
  d.compute('sqrt(2)*x');
  assert.equal(d.view.ans,'sqrt(2)*x');
  assert.match(d.keys('toggle').last,/1\.41421356/);
  assert.equal(d.keys('toggle').last,'sqrt(2)*x');
  assert.equal(d.compute('simplify(Ans^2-2*x^2)'),'0');
});
