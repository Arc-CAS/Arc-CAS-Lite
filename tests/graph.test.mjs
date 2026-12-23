import {test} from 'node:test';
import assert from 'node:assert/strict';
import {device} from './host.mjs';
const compact=d=>d.label().replaceAll(' ','').replaceAll('−','-');
function plot(d,...curves) {
  d.keys('menu','f2');
  while(d.view.targets.filter(t=>t[4].startsWith('curve:')).length>1)d.keys('f3');
  for(const [i,s] of curves.entries()) {
    if(i) d.keys('f2');
    d.keys('clear','paste:'+s);
  }
  const view=d.keys('exec');
  assert.equal(view.page,'plot',view.notice+' '+curves);
  return view;
}
const lines=(d,ink)=>d.view.commands.filter(c=>c[0]===1 && c[5]===ink);
function setWindow(d,values) {
  d.keys('f5','exec');
  assert.equal(d.view.page,'window');
  for(const [i,s] of values.entries()) {
    if(i)d.keys('next');
    d.keys('clear','paste:'+s);
  }
  return d.keys('f1');
}
test('1–4 条曲线、物理键、视窗范围、图例和坐标表',async()=>{
  const d=await device();
  plot(d,'x','x^2','sin(x)','cos(x)');
  for(const color of [0x5644cf,0x00796d,0xb53346,0x1660b8])assert.ok(lines(d,color).length>30);
  assert.equal(d.keys('f1','f2').warning,true);
  d.keys('f1','f2');assert.ok(d.label().includes('-6.25'));
  d.keys('f3','left');assert.ok(d.label().includes('-13'));
  d.keys('txt:0');assert.ok(d.label().includes('-10'));
  assert.equal(setWindow(d,['1','-1','-2','2']).warning,true);
  d.keys('exit','exit');assert.equal(d.view.page,'plot');
  assert.equal(setWindow(d,['-2','2','-1','1']).page,'plot');
  assert.ok(d.label().includes('-2'));
  d.keys('f4','up','left');assert.ok(d.view.tracing);
  assert.equal(d.keys('f6').page,'coordinates');
  assert.match(d.label(),/坐标表/);
  d.keys('down','f3','f1');assert.ok(d.view.tracing);
  d.keys('exit');assert.equal(d.view.tracing,false);
  d.keys('f5','txt:3','exit');assert.equal(lines(d,0xe8ecf5).length,0);
  d.keys('f1','drawings');assert.equal(d.view.page,'drawings');
  assert.equal(d.keys('exec').page,'plot');
});
test('分母极点不连线、不报根，空视窗和重合曲线有说明',async()=>{
  const d=await device();
  plot(d,'1/x');
  for(const c of lines(d,0x5644cf)) assert.ok(!(c[1]/(c[7]||1)<160 && c[3]/(c[7]||1)>=160),'不能跨越 x=0');
  d.keys('f6','txt:1'); assert.equal(d.view.points,0);assert.match(d.view.notice,/未找到/);
  d.keys('txt:4');assert.match(d.view.notice,/积分/);
  plot(d,'tan(x)');d.keys('f6','txt:1');
  assert.equal(d.view.points,7);
  plot(d,'sin(x)','sin(x)');d.keys('f6','txt:3');assert.match(d.view.notice,/重合/);
  d.keys('menu','f2','clear','paste:sqrt(-20-x^2)','exec');assert.match(d.view.notice,/实值/);
  d.keys('clear','paste:2*z','exec');assert.match(d.view.notice,/实值|采样/);
});
test('符号与数值根、切点、导数、积分和范围过滤',async()=>{
  const d=await device();
  plot(d,'x^2-4');d.keys('f6','txt:1');assert.equal(d.view.points,2);
  assert.match(compact(d),/x=-2y=0/);
  d.keys('f4');assert.match(compact(d),/x=2y=0/);
  d.keys('f1');assert.equal(d.view.page,'plot');
  setWindow(d,['0','5','-4','8']);
  d.keys('f6','txt:1');assert.equal(d.view.points,1);
  d.keys('f1','txt:0');
  plot(d,'(x-1)^2');d.keys('f6','txt:1');assert.equal(d.view.points,1);
  plot(d,'x^3-3*x');d.keys('f6','txt:2');assert.equal(d.view.points,2);assert.match(compact(d),/x=-1y=2/);
  plot(d,'x');setWindow(d,['0','4','-5','5']);d.keys('f6','txt:4');assert.match(compact(d),/=8/);
});
test('两条超越曲线的交点、坐标核验和只读作用域',async()=>{
  const d=await device();
  d.keys('f1');d.compute('assume(x,positive)');d.compute('v:=1/3');
  plot(d,'X+2','sin(X)');d.keys('f6','txt:3');assert.equal(d.view.points,1);
  assert.match(compact(d),/x≈-2\.55419595/);
  assert.match(compact(d),/y≈-0\.55419595/);
  assert.equal(d.view.ans,'1/3');
  d.keys('f1');assert.equal(d.view.page,'plot');
  plot(d,'ln(x)','x-2');d.keys('f6','txt:3','f6');assert.equal(d.view.points,2);
  assert.match(compact(d),/0\.158594/);d.keys('f4');assert.match(compact(d),/3\.14619/);
  d.keys('menu','f1');assert.equal(d.compute('solve(x^2=9,x)'),'[3]');
  assert.match(d.compute('int(1/x,x,-1,1)'),/^!积分/);
  assert.equal(d.compute('v*3'),'1');
});
test('自定义函数绘图、角度制和重开绘图记录',async()=>{
  const d=await device();
  d.keys('f1');d.compute('f(t):=t^2-1');
  plot(d,'f(x)');d.keys('f6','txt:1');
  assert.equal(d.view.points,2);
  plot(d,'sin(x)');d.keys('angle');setWindow(d,['0','180','-2','2']);
  d.keys('f4');assert.match(compact(d),/90,1/);
  const saved=d.snapshot();
  const other=await device();assert.ok(other.restore(saved));
  other.keys('f2','drawings','exec','f4');
  assert.equal(other.view.page,'plot');assert.equal(other.view.degree,true);
  assert.match(compact(other),/90,1/);
});
