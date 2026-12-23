import {test} from 'node:test';
import assert from 'node:assert/strict';
import {device} from './host.mjs';
import {tasks,expected} from './cases.mjs';

test('主页编号、插件裁剪、F1–F6 与帮助',async()=>{
  const d=await device({statistics:false});
  assert.equal(d.view.route,'home');
  assert.doesNotMatch(d.label(),/统计/);
  assert.equal(d.keys('txt:3').page,'settings');
  assert.equal(d.keys('f9','menu','f2').page,'graph');
  assert.equal(d.keys('menu','f6','end','exec').page,'message');
  assert.match(d.label(),/v0.0.7/);
  d.keys('exit','exit','menu','f1');
  assert.deepEqual(d.view.targets.slice(-6).map(t=>t[5]),['运算','模板','变量','编辑','历史','计算']);
  assert.equal(d.view.count,0);
});

test('每个运算都可通过目录和引导填入示例，并经真正编辑器提交',async()=>{
  const d=await device();d.keys('f1');
  let previous=-1;
  for(let i=0;i<tasks.length;i++) {
    const task=tasks[i];
    if(task.name==='conjugate') d.keys('settings','txt:4','txt:2','menu','f1');
    d.keys('clear','f1','txt:'+(task.group+1));
    if(task.group!==previous)previous=task.group;
    const index=tasks.filter((t,n)=>n<i && t.group===previous).length;
    for(let k=0;k<index;k++) d.keys('down');
    d.keys('exec');
    assert.equal(d.view.page,'guide',task.label);
    d.keys('f3');
    for(const arg of task.args) d.keys('exec');
    assert.equal(d.view.page,'cas',task.label);
    assert.ok(!d.view.warning,task.label+' '+d.view.notice);
    if(expected[i] instanceof RegExp) assert.match(d.view.ans,expected[i],task.label);
    else assert.equal(d.view.ans,expected[i],task.label);
  }
  assert.equal(d.view.count,81);
  d.keys('f1','txt:2','exec','f3','txt:x','tpl:square','txt:-','txt:5','txt:*','txt:x','txt:+','txt:4','exec','exec');
  assert.equal(d.view.ans,'[1,4]');
});

test('面板与物理输入、三步退格、选择和撤销',async()=>{
  const d=await device();d.keys('txt:1','txt:x','tpl:square');
  assert.equal(d.view.draft,'x^2');
  assert.deepEqual(d.keys('delete').cursor,[[0,1],1]);
  assert.match(d.keys('delete').draft,/□/);
  assert.equal(d.keys('delete').draft,'x');
  assert.equal(d.keys('undo','undo').draft,'x^2');
  assert.equal(d.keys('redo','redo').draft,'x');
  d.keys('txt:+','txt:2','txt:)','tpl:square');
  assert.equal(d.view.draft,'(x+2)^2');
  assert.equal(d.keys('selectAll','copy').clipboard,'(x+2)^2');
  assert.equal(d.keys('cut').draft,'');
  assert.equal(d.keys('paste').draft,'(x+2)^2');
  assert.equal(d.keys('exec').ans,'(x+2)^2');
  d.keys('txt:8','txt:/','txt:2','txt:*','txt:2','exec');
  assert.equal(d.view.ans,'8');
  for(const [s,expected] of [['sin(x^2)+3','sin(x^2)+3'],['sqrt(4/9)+3','11/3'],
    ['2^3^2','512'],['-2^2','-4'],['(-2)^2','4'],['2^-3','1/8'],
    ['1/3+1/6','1/2'],['2/3/4','1/6'],['sum(1/k^2,k,1,inf)','1/6*pi^2'],
    ['A:=[1 2;3 4]','[[1,2],[3,4]]'],['A.^2','[[1,4],[9,16]]']]) {
    d.keys('clear');d.type(s);d.keys('exec');
    assert.equal(d.view.ans,expected,s+' '+d.view.notice);
  }
});
test('24 个结构模板、默认参数、光标定位和矩阵边界',async()=>{
  const d=await device();d.keys('txt:1');
  const templates=JSON.parse(d.string(d.api.templates()));
  assert.equal(templates.length,24);
  for(let i=0;i<24;++i) {
    d.keys('clear','f2');
    assert.equal(d.view.targets.filter(t=>t[4].startsWith('tplpick:')).length,24);
    d.pick(templates[i][1]);
    if(d.view.page==='matrix') d.keys('exec');
    assert.match(d.view.draft,/□/,templates[i][1]);
    assert.equal(d.view.page,'cas');
  }
  d.keys('clear','tpl:definite','txt:x','right','txt:x','right','txt:0','exec');
  assert.ok(d.view.warning);
  assert.deepEqual(d.view.cursor,[[0,3],0]);
  assert.equal(d.keys('txt:4','exec').ans,'8');
  d.keys('tpl:definite','txt:x','right','txt:x','exec');
  assert.match(d.view.ans,/x\^2/);
  assert.equal(d.keys('tpl:root','txt:9','exec').ans,'3');
  assert.equal(d.keys('tpl:higher','txt:x','tpl:square','right','txt:x','exec').ans,'2*x');
  assert.equal(d.keys('tpl:mixed','right','txt:1','down','txt:4','exec').ans,'1/4');
  d.keys('tpl:frac','txt:4','down','delete');
  assert.equal(d.view.draft,'4');
  d.keys('clear','tpl:matrix','exec','txt:1','right','txt:2','right','txt:3','right','txt:4');
  assert.equal(d.view.draft,'[1,2;3,4]');
  assert.equal(d.keys('f2').targets.filter(t=>t[4].startsWith('tplpick:')).length,28);
  d.pick('添加末行');d.keys('resize:1');
  assert.equal(d.view.draft,'[1,2,□;3,4,□;□,□,□]');
  d.keys('resize:3','resize:2');
  assert.equal(d.keys('exec').ans,'[[1,2],[3,4]]');
  d.keys('tpl:matrix','txt:9','right','right','right','right','down','txt:9','right','right','right','exec');
  assert.equal(d.view.draft.split('□').length-1,144);
  assert.equal(d.keys('resize:1').warning,true);
});
test('精确与近似只影响显示，历史带回、自动近似、M 和单次预览',async()=>{
  const d=await device();d.keys('f1');
  assert.equal(d.compute('2/6'),'1/3');
  const calls=d.packets.length;
  assert.match(d.keys('toggle').last,/^0\.333/);
  assert.equal(d.keys('toggle').last,'1/3');
  assert.equal(calls,d.packets.length);
  assert.equal(d.keys('txt:*','txt:3','exec').last,'1');
  assert.equal(d.compute('9/2'),'4.5');
  assert.equal(d.keys('toggle','toggle').ans,'9/2');
  assert.equal(d.compute('18/4'),'9/2');
  assert.equal(d.keys('toggle').last,'4.5');
  assert.equal(d.keys('up','up','exec').draft,'18/4');
  assert.equal(d.keys('clear','up','exec').draft,'4.5');
  d.keys('clear','memory:add');
  assert.equal(d.view.memory,'9/2');
  d.keys('tpl:M','txt:*','txt:2','exec');
  assert.equal(d.view.ans,'9');
  assert.equal(d.keys('memory:clear').memory,'0');
  d.keys('toggle','paste:sqrt(8)','approx');
  assert.match(d.view.last,/^2\.828/);
  assert.equal(d.keys('f5').page,'history');
  assert.equal(d.keys('f1').page,'detail');
  assert.equal(d.keys('f4').clipboard,'2*sqrt(2)');
  assert.equal(d.keys('f1').draft,'sqrt(8)');
});
test('函数目录、专业模式、单行输入、科学常数与会话恢复',async()=>{
  const d=await device(); d.keys('f1','f3','exec','txt:1','txt:3');
  assert.equal(d.view.draft,'phys(c)');
  d.keys('txt:c','exec');
  assert.equal(d.view.ans,'299792458*c');
  d.keys('settings','txt:2','txt:2','menu','f1','f1','txt:3','exec');
  assert.equal(d.view.page,'cas');assert.match(d.view.draft,/diff.*□/);
  d.keys('clear','settings','txt:1','txt:2','menu','f1');assert.ok(d.view.linear);
  d.type('sin(pi/3)');d.keys('exec');assert.equal(d.view.ans,'sqrt(3)/2');
  d.compute('v:=1/7');d.compute('q(t):=v*t');d.compute('assume(x,positive)');
  d.keys('memory:add','settings','txt:1','txt:1','menu','f1','tpl:frac','txt:8','down');
  const draft=d.view.draft,where=d.view.cursor,snapshot=d.snapshot();
  const restored=await device();
  assert.ok(restored.restore(snapshot));
  restored.keys('f1');assert.equal(restored.view.draft,draft);assert.deepEqual(restored.view.cursor,where);
  assert.equal(restored.keys('txt:4','exec').ans,'2');
  assert.equal(restored.compute('q(7)'),'1');
  assert.equal(restored.compute('solve(x^2=4,x)'),'[2]');
  assert.ok(!restored.restore(snapshot.slice(0,-4)));
  assert.equal(restored.compute('v*7'),'1');
  restored.keys('reset','exec','f1');
  assert.equal(restored.view.count,0);
  assert.equal(restored.compute('v'),'v');
});
test('小屏、竖屏、大屏绘图命令有效，触摸定位与拖选',async()=>{
  const d=await device();
  for(const [w,h] of [[320,240],[240,320],[760,420],[320,172]]) {
    d.resize(w,h);d.keys('menu','f1','clear','tpl:frac','txt:3','down','txt:4');
    for(const t of d.view.targets) {
      assert.ok(t[0]>=0 && t[1]>=0 && t[0]+t[2]<=w && t[1]+t[3]<=h,JSON.stringify(t));
    }
    const glyph=d.view.commands.find(c=>c[0]===2 && c[8]==='3');
    assert.ok(glyph);
    d.emit('@tap',2,glyph[1],glyph[2]);
    assert.equal(d.view.selected,'3');
    assert.equal(d.keys('txt:8','exec').ans,'2');
    assert.equal(d.keys('f2').targets.filter(t=>t[4].startsWith('tplpick:')).length,24);
  }
});

test('单行模板、分号、普通除法和括号的边界',async()=>{
  const d=await device();d.keys('f1');
  for(const [s,result] of [['3!^2','36'],['sin(pi/3)+1','1/2*sqrt(3)+1'],['1/(2+3)+2','11/5'],
        ['(2+3)^(-2)','1/25'],['2/3^2','2/9'],['(2^3)^2','64']]){
    d.keys('clear');d.type(s);d.keys('exec');assert.equal(d.view.ans,result,s+' '+d.view.notice);
  }
  d.keys('settings','txt:1','txt:2','menu','f1','tpl:frac','txt:4','next','txt:8','exec');
  assert.equal(d.view.ans,'1/2');
});
test('独立 Giac 实例回收后保留绑定、历史、草稿、数域与假设',async()=>{
  const d=await device();assert.equal(d.heap(),64*1024*1024);
  d.keys('f1');d.compute('a:=x^2');d.compute('assume(x,positive)');d.compute('f(t):=a*t');
  d.compute('1/3');d.keys('memory:add','tpl:sqrt','txt:2');
  const prior=d.snapshot();assert.equal(d.refresh(true),true);
  assert.equal(d.snapshot(),prior);
  assert.equal(d.keys('exec').ans,'sqrt(2)');
  assert.equal(d.compute('solve(a=4,x)'),'[2]');
  assert.equal(d.compute('diff(f(3),x)'),'6*x');
  assert.equal(d.compute('M*3'),'1');
  d.keys('settings','txt:4','txt:2','menu','f1');
  assert.equal(d.refresh(true),true);
  assert.equal(d.compute('sqrt(-1)'),'i');
});
