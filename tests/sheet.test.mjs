import {test} from 'node:test';
import assert from 'node:assert/strict';
import {device} from './host.mjs';

function collect(d){
  assert.equal(d.view.page,'report',d.view.notice);
  const metrics={};
  function read(){
    for(const t of d.view.targets) if(t[4].startsWith('pick:')){
      const [label,value]=t[5].split('   '); metrics[label]=value;
    }
  }
  read();
  for(let i=0;i<21;++i){d.keys('down');read();}
  d.keys('home');
  return metrics;
}
function cell(d,name){
  const entry=d.view.targets.find(t=>t[5].startsWith(name+' '));
  assert.ok(entry,'单元格 '+name+' 不可见');
  return entry[5].slice(name.length+1);
}
function numer(s){
  const parts=s.replace('≈ ','').split('/').map(Number);
  return parts[0]/(parts[1]||1);
}
function near(s,v,eps=1e-10){assert.ok(Math.abs(numer(s)-v)<eps,s+' != '+v);}
test('逐格公式、相对引用、填充、改写、插行删除、排序与撤销',async()=>{
  const d=await device();
  d.keys('f3');
  for(const n of [4,2,1,3]) d.keys('txt:'+n,'exec');
  d.pick('Y');d.type('2*X1+1');d.keys('exec','up','f3','txt:3','exec');
  assert.equal(cell(d,'Y4'),'7');assert.equal(cell(d,'Y1'),'9');
  d.keys('left','f3','txt:6');
  assert.equal(cell(d,'X1'),'1');assert.equal(cell(d,'Y1'),'3');assert.equal(cell(d,'Y4'),'9');
  d.keys('f3','txt:4');assert.equal(cell(d,'X1'),'');assert.equal(cell(d,'Y2'),'3');
  d.keys('txt:7','exec','up');assert.equal(cell(d,'Y2'),'3');
  d.keys('f3','txt:5','exec');assert.equal(cell(d,'Y1'),'3');
  d.keys('undo');assert.equal(cell(d,'X1'),'7');
  d.keys('clear');assert.equal(cell(d,'X1'),'');
  d.keys('undo');assert.equal(cell(d,'X1'),'7');
  const snap=d.snapshot();
  d.keys('paste:'+('A'.repeat(513)));assert.equal(d.view.warning,true);
  assert.equal(d.snapshot(),snap);
  assert.equal(d.keys('paste:1\t2\t3\t4').warning,true);
  assert.equal(d.keys('paste:'+'1\n'.repeat(161)).warning,true);
});
test('频数与四分位数，报告带入、详情、箱线图和数据恢复',async()=>{
  const d=await device();
  d.keys('f1');d.compute('a:=7');d.keys('paste:x+2','menu','f3','paste:1\t3\t2\n2\t5\t1\n3\t7\t2\n4\t9\t3','f1','exec');
  let m=collect(d);
  assert.deepEqual([m['样本数 n'],m['平均值'],m['总体方差'],m['样本方差'],m['中位数'],m['下四分位 Q1'],m['上四分位 Q3']],
    ['8','11/4','23/16','23/14','3','3/2','4']);
  assert.equal(d.view.ans,'7');
  d.keys('f6');assert.equal(d.view.page,'chart');assert.match(d.label(),/箱线图/);
  d.keys('right');assert.match(d.label(),/下四分位/);
  d.keys('exit','down','f1','f4');assert.equal(d.view.clipboard,'11/4');
  d.keys('f1');assert.equal(d.view.page,'cas');assert.equal(d.view.draft,'11/4');
  assert.equal(d.keys('undo').draft,'x+2');
  const next=await device();assert.ok(next.restore(d.snapshot()));
  next.keys('menu','f3','f1','txt:3');
  m=collect(next);
  assert.equal(m['总体协方差'],'23/8');assert.equal(m['相关系数 r'],'1');
  next.keys('exit','f3','txt:2','f1','exec');
  assert.equal(collect(next)['平均值'],'5/2');
});
test('确定性随机加权数据与逐项展开统计对照',async()=>{
  const d=await device();d.keys('f3');
  let seed=9321;
  const rand=n=>{seed=(1664525*seed+1013904223)>>>0;return seed%n;};
  const mean=a=>a.reduce((x,y)=>x+y,0)/a.length;
  const mid=a=>mean(a.slice(Math.floor((a.length-1)/2),Math.floor(a.length/2)+1));
  for(let k=0;k<20;++k) {
    const rows=Array.from({length:6},()=>[rand(25)-12,rand(20)-8,rand(4)+1]);
    const x=rows.flatMap(([v,,f])=>Array(f).fill(v));
    const y=rows.flatMap(([,v,f])=>Array(f).fill(v));
    const u=mean(x),v=mean(y);
    d.keys('paste:'+rows.map(r=>r.join('\t')).join('\n'),'f1','exec');
    const report=collect(d);
    near(report['平均值'],u); near(report['总体方差'],mean(x.map(t=>(t-u)**2)));
    near(report['样本方差'],mean(x.map(t=>(t-u)**2))*x.length/(x.length-1));
    const ordered=x.slice().sort((a,b)=>a-b);
    near(report['中位数'],mid(ordered));near(report['下四分位 Q1'],mid(ordered.slice(0,Math.floor(x.length/2))));
    near(report['上四分位 Q3'],mid(ordered.slice(Math.ceil(x.length/2))));
    d.keys('exit','f1','txt:3');
    near(collect(d)['总体协方差'],mean(x.map((t,i)=>(t-u)*(y[i]-v))));
    d.keys('exit');
  }
});
test('七种模型的已知系数、决定系数、拟合图及配对散点',async()=>{
  const d=await device();d.keys('f3');
  const tests=[
    ['1\t3\n2\t5\n3\t7\n4\t9',[1,2]],
    ['0\t1\n1\t4\n2\t9\n3\t16',[1,2,1]],
    ['0\t1\n1\t2\n2\t9\n3\t28',[1,0,0,1]],
    ['1\t1\ne\t3\ne^2\t5\ne^3\t7',[1,2]],
    ['0\t2\n1\t4\n2\t8\n3\t16',[2,Math.log(2)]],
    ['1\t3\n2\t12\n3\t27\n4\t48',[3,2]],
    ['1\t7\n2\t4\n3\t3\n6\t2',[1,6]]
  ];
  for(const [k,[table,coefficients]] of tests.entries()) {
    d.keys('paste:'+table,'f2','txt:'+(k+1));
    const metrics=collect(d);
    coefficients.forEach((coef,i)=>near(metrics['abcd'[i]],coef));
    near(metrics['决定系数 R²'],1);
    d.keys('f6');assert.equal(d.view.page,'chart');
    assert.match(d.label(),/回归图/);
    assert.ok(d.view.commands.filter(c=>c[0]===1 && c[5]===0x5644cf).length>60,'拟合采样 '+k);
    d.keys('right');assert.match(d.label(),/2 \/ 4/);
    d.keys('exit','exit');
  }
  d.keys('f1','txt:3','f6');assert.match(d.label(),/散点图/);
});
test('单样本、循环引用、频数总量、配对缺失、模型定义域与退化输入',async()=>{
  const d=await device();d.keys('f3','txt:7','exec','f1','exec');
  const m=collect(d);assert.equal(m['样本方差'],'—');assert.equal(m['上四分位 Q3'],'7');
  d.keys('exit','home','paste:X1+1','f1','exec');assert.match(d.view.notice,/循环/);
  d.keys('exit','paste:1\t2\t0','f1','exec');assert.match(d.view.notice,/频数/);
  d.keys('exit','paste:1\t2\t10000','f1','exec');assert.equal(collect(d)['样本数 n'],'10000');
  d.keys('exit','paste:1\t2\t10000\n2\t3\t2','f1','exec');assert.match(d.view.notice,/10000/);
  d.keys('exit','paste:1\t2\t1\n2\t\t1','f1','txt:3');assert.match(d.view.notice,/Y2/);
  d.keys('exit','paste:-1\t3\t1\n0\t2\t1','f2','txt:4');assert.match(d.view.notice,/正数/);
  d.keys('txt:7');assert.match(d.view.notice,/零/);
  d.keys('exit','paste:1\t2\n1\t3','f2','exec');assert.ok(d.view.warning);
});
test('统计公式只读、当前角度、函数、编辑退出及持久化',async()=>{
  const d=await device();d.keys('f1');d.compute('f(t):=2*t+1');d.compute('3/7');
  d.keys('menu','f3','angle','paste:sin(30)\t=f(X1)\nAns\t=2*x2');
  assert.equal(cell(d,'X1'),'1/2');assert.equal(cell(d,'Y1'),'2');assert.equal(cell(d,'Y2'),'6/7');
  d.keys('f4','clear','txt:9');
  const other=await device();assert.ok(other.restore(d.snapshot()));
  assert.equal(other.keys('f3').draft,'9');
  other.keys('exit');assert.equal(cell(other,'X1'),'1/2');
  other.keys('paste:a:=4','f1','exec');assert.ok(other.view.warning);
  assert.equal(other.view.ans,'3/7');
  other.keys('menu','f1');assert.equal(other.compute('a'),'a');
});
