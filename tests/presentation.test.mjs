import {test} from 'node:test';
import assert from 'node:assert/strict';
import {device} from './host.mjs';
import {tasks,expected,constants} from './cases.mjs';

async function start(){
  const d=await device({width:1440,height:520});
  d.keys('f1');
  return d;
}
const hit=(d,key)=>d.view.targets.find(t=>t[4]===key);
const glyphs=(d,key='caret')=>{
  const rect=hit(d,key);
  assert.ok(rect,d.view.page+' '+key);
  return d.view.commands.filter(c=>c[0]===2 && c[2]>=rect[1] && c[2]<rect[1]+rect[3]);
};
const text=marks=>marks.map(c=>c[8]).join('');
const answer=d=>glyphs(d,'detail:'+(d.view.count-1));
const source=d=>glyphs(d,'reuse:'+(d.view.count-1));
function scripts(marks,letter){
  const result=[];
  for(let i=0;i<marks.length;++i) {
    if(marks[i][8]!==letter) continue;
    let digits='';
    for(let j=i+1;j<marks.length && /^\d$/.test(marks[j][8]);++j) {
      const a=marks[i],b=marks[j];
      assert.ok(b[1]>a[1] && b[2]>a[2] && b[4]<a[4] && b[4]>=11,JSON.stringify([a,b]));
      digits+=b[8];
    }
    if(digits)result.push(digits);
  }
  return result;
}

test('周期解局部编号与笔画、滚动、详情、清空和会话恢复均不改写真实结果',async()=>{
  const d=await start();
  const expr='solve(tan(x)*tan(5x)=0,x)';
  const exact='[n_0*pi,-1/5*(-5*n_1*pi-2*pi),-1/5*(-5*n_2*pi+2*pi),-1/5*(-5*n_3*pi-pi),-1/5*(-5*n_4*pi+pi)]';
  for(let i=0;i<3;++i){
    if(i===0)d.type(expr);else d.keys('paste:'+expr);
    assert.doesNotMatch(text(glyphs(d)),/[×*·]/);
    d.keys('exec');
    assert.equal(d.view.last,exact);
    const raw=d.view.ans;
    assert.equal(raw,exact.replace(/n_(\d+)/g,(_,v)=>'n_'+(+v+5*i)));
    const asks=d.packets.length;
    const verify=()=>{
      assert.doesNotMatch(text(source(d))+text(answer(d)),/[×*·_]/);
      assert.equal(text(answer(d)).match(/,/g).length,4);
      assert.deepEqual(scripts(answer(d),'n'),['0','1','2','3','4']);
      assert.match(hit(d,'detail:'+(d.view.count-1))[5],/n₀/);
    };
    verify();
    d.keys('toggle','toggle');verify();
    const snapshot=d.snapshot();
    d.resize(320,240);assert.match(text(answer(d)),/π/);
    d.keys('right','end');assert.ok(scripts(answer(d),'n').includes('4'));
    d.keys('exit');d.resize(1440,520);verify();
    d.keys('f5');assert.match(d.label(),/n₀/);
    d.keys('f1');verify();
    assert.equal(d.keys('f4').clipboard,raw);
    d.keys('exit','exit');
    assert.equal(d.packets.length,asks);
    assert.equal(d.view.ans,raw);
    if(i===1) {
      d.keys('f5','f4','exec');
      assert.equal(d.view.count,0);
      assert.equal(d.view.ans,raw);
    }
    if(i===2) {
      const restored=await start();
      assert.ok(restored.restore(snapshot));
      restored.keys('menu','f1');
      assert.equal(restored.view.ans,raw);
      assert.deepEqual(scripts(answer(restored),'n'),['0','1','2','3','4']);
    }
  }
});

test('自动参数、用户变量、连续数字下标与导数常数分别保留身份',async()=>{
  const d=await start();
  d.compute('solve(sin(x)=0,x)');
  d.compute('solve(sin(x)=0,x)');
  assert.equal(d.compute('solve(sin(x)=n_0,x)'),'[2*n_1*pi+asin(n_0),2*n_1*pi-asin(n_0)+pi]');
  assert.match(d.view.ans,/n_2/);
  assert.deepEqual(scripts(answer(d),'n'),['1','0','1','0']);
  assert.equal(d.compute('n_77'),'n_77');
  assert.deepEqual(scripts(answer(d),'n'),['77']);
  assert.equal(d.compute('c_19'),'c_19');
  assert.deepEqual(scripts(answer(d),'c'),['19']);
  assert.equal(d.compute("ode(y''+y=0,y,x)"),'c_0*cos(x)+c_1*sin(x)');
  assert.deepEqual(scripts(answer(d),'c'),['0','1']);
  assert.equal(d.compute('x_12^2'),'x_12^2');
  const marks=answer(d).filter(c=>c[8]!=='=');
  assert.equal(text(marks),'x122');
  assert.ok(marks[1][2]>marks[0][2] && marks[2][2]===marks[1][2] && marks[3][2]<marks[0][2]);
  d.keys('clear','paste:x_12');
  assert.deepEqual(scripts(glyphs(d),'x'),['12']);
  d.keys('left','txt:3');
  assert.equal(d.view.draft,'x_132');
  d.keys('undo','selectAll','copy');assert.equal(d.view.clipboard,'x_12');
  d.keys('clear','paste:n_12:=42','exec','f3','end');
  assert.match(d.label(),/n₁₂/);
  d.keys('exec');assert.equal(d.view.draft,'n_12');
  assert.equal(d.keys('exec').ans,'42');
});

test('乘法、科学记数、矩阵、比较符和未完成的算式均可辨认，单行输入保留源码',async()=>{
  const d=await start();
  for(const [input,label] of [
    ['2*pi*x','2πx'],['2*3','2×3'],['3*4^2','3×42'],['2*e','2·e'],
    ['p*i','p·i'],['u*v','u·v'],['x*(y+1)','x·y+1'],['q_1*q_2','q1·q2'],
    ['1e-4*x','1e−4x'],['2*','2×'],['a_b_c','a_b_c'],['A.*B','A.*B'],
    ['x<=2','x≤2'],['x>=2','x≥2'],['x!=2','x≠2'],['u:=3','u≔3'],
    ["y'","y′"],['inf','∞'],['spin','spin'],['x2pi','x2pi']
  ]){
    for(const paste of [true,false]){
      d.keys('clear');
      if(paste)d.keys('paste:'+input);else d.type(input);
      assert.equal(text(glyphs(d)),label,input+' paste='+paste);
    }
  }
  d.keys('clear');d.type('2*x');
  assert.equal(d.view.draft,'2*x');
  d.keys('left','delete');assert.equal(d.view.draft,'2x');
  d.keys('undo');assert.equal(d.view.draft,'2*x');
  d.keys('settings','txt:1','txt:2','menu','f1','clear');
  d.type('2*pi*x_15');
  assert.equal(text(glyphs(d)),'2*pi*x_15');
  assert.equal(d.keys('exec').ans,'2*x_15*pi');
  assert.deepEqual(scripts(answer(d),'x'),['15']);
});

test('分段结果、逻辑连接与单侧极限保留条件、方向和运算优先级',async()=>{
  const d=await start();
  assert.equal(d.compute('piecewise(-x,x<0,x)'),'piecewise(0>x,-x,x)');
  const row=answer(d);
  assert.equal(text(row),'=−x,0>xx其他');
  assert.ok(row[1][2]===row[4][2] && row.at(-1)[2]>row[1][2]);
  assert.equal(d.compute('solve(x^2<9,x)'),'[((x>-3) and (x<3))]');
  assert.equal(text(answer(d)),'=x>−3∧x<3');
  assert.equal(d.compute('leftlimit(1/x,x,0)'),'-inf');
  assert.match(text(source(d)),/limx→0−/);
  assert.equal(d.compute('rightlimit(1/x,x,0)'),'inf');
  assert.match(text(source(d)),/limx→0\+/);
  assert.equal(d.compute('solve(x^2=4,x)'),'[-2,2]');
  assert.equal(text(answer(d)),'=−2,2');
  for(const [formula,result] of [['symsum(k,k,1,4)','10'],['nthroot(27,3)','3'],['ln(8,2)','3'],['lim(sin(x)/x,x,0)','1']]) {
    assert.equal(d.compute(formula),result);
    assert.doesNotMatch(text(source(d)),/symsum|nthroot|ln/);
  }
});

test('逐槽填满全部结构模板并核对可见原式、结果和实际 Giac 值',async()=>{
  const d=await start();
  const samples={
  frac:['1/2','2','4'], sqrt:['3','9'], power:['8','2','3'], definite:['2','sin(x)','x','0','pi'],
  diff:['2*x','x^2','x'], limit:['1','sin(x)/x','x','0'], matrix:['[[1,2],[3,4]]','1','2','3','4'],
  indefinite:['-cos(x)','sin(x)','x'], higher:['6*x','x^3','x','2'], partial:['2*x*y','x^2*y','x'],
  sum:['14','k^2','k','1','3'], prod:['24','k','k','1','4'], mixed:['5/3','1','2','3'],
  cube:['27','3'], cbrt:['3','27'], root:['3','81','4'], abs:['3','-3'], inverse:['1/5','5'],
  factorial:['120','5'], index:['x_12','x','12'], log:['3','8','2'], piecewise:['5','5','2>1','7'],
  vector:['[1,2,3]','1','2','3'], system:['[[3,2]]','x+y=5','x-y=1','x','y']
};
  assert.deepEqual(Object.keys(samples),JSON.parse(d.string(d.api.templates())).map(t=>t[0]));
  for(const [id,[want,...args]] of Object.entries(samples)){
    d.keys('clear');
    if(['power','inverse'].includes(id))d.keys('paste:'+args.shift());
    d.keys('tpl:'+id);
    if(d.view.page==='matrix')d.keys('exec');
    args.forEach((s,i)=>{if(i)d.keys('next');d.keys('paste:'+s);});
    assert.doesNotMatch(d.view.draft,/□/,id);
    assert.ok(glyphs(d).length>0,id);
    if(id==='system')assert.match(text(glyphs(d)),/→x, y/);
    d.keys('exec');
    assert.ok(!d.view.warning,id+' '+d.view.notice);
    assert.equal(d.view.ans,want,id);
    assert.ok(source(d).length>0 && answer(d).length>1,id);
    assert.doesNotMatch(text(answer(d)),/[_*^/]/,id);
  }
});

test('运算目录全部原式与答案经过二维排版，逐项核对原始结果',async()=>{
  const d=await start();
  for(const [i,task] of tasks.entries()) {
    if(task.name==='conjugate') d.keys('settings','txt:4','txt:2','menu','f1');
    d.compute(task.source);
    assert.ok(!d.view.warning,task.name+' '+d.view.notice);
    if(expected[i] instanceof RegExp)assert.match(d.view.ans,expected[i],task.name);
    else assert.equal(d.view.ans,expected[i],task.name);
    for(const row of [source(d),answer(d)]) {
      assert.ok(row.length>0,task.name);
      for(const c of row) {
        assert.ok(c[4]>=10 && c[3]>0 && c[1]>=0 && c[1]+c[3]<d.view.width,task.source);
        assert.ok(!['*','_','^','/','and','or','piecewise','□'].includes(c[8]),task.source+' '+text(row));
      }
    }
  }
  assert.equal(d.view.count,tasks.length);
});

test('列表选中与未选中主标题均加粗，副标题在横竖布局里都更小更浅',async()=>{
  const d=await start();
  for(const [w,h,panel] of [[320,240,0],[240,320,0],[320,172,0],[390,456,4],[1024,740,4]]) {
    d.resize(w,h,panel);
    for(const key of ['f1','f3']) {
      d.keys(key);
      for(const focus of ['home','down']) {
        d.keys(focus);
        for(const row of d.view.targets.filter(t=>t[4].startsWith('pick:'))) {
          const [title,hint]=glyphs(d,row[4]);
          assert.equal(title[7],1);
          if(title[8]==='上次结果 Ans' && !d.view.ans) {
            assert.equal(title[2],row[1]+Math.floor(row[3]/2));continue;
          }
          assert.equal(hint[7],0);
          assert.ok(title[4]>hint[4] && title[4]-hint[4]<=3);
          for(const shift of [0,8,16])assert.ok(((title[5]>>shift)&255)<((hint[5]>>shift)&255));
          assert.ok(title[2]-title[4]/2>=row[1] && hint[2]+hint[4]/2<row[1]+row[3]);
          if(w<500)assert.ok(hint[2]-title[2]>(title[4]+hint[4])/2);
          else assert.ok(hint[1]>title[1]+title[3]);
        }
      }
      d.keys('exit');
    }
  }
});

test('逐键选取完整变量作为底数与分子，保留隐式系数、撤销和选区',async()=>{
  const d=await start();
  for(const [input,draft,want] of [
    ['n_12^2','n_12^2','n_12^2'],['n_12/2','n_12/2','1/2*n_12'],
    ['2n_12^2','2*n_12^2','2*n_12^2'],['12x2^2','12*x2^2','12*x2^2'],
    ['x_0^2+y_1^2','x_0^2+y_1^2','x_0^2+y_1^2'],
    ['2e3x^2','2e3*x^2','2000*x^2'],['2.1x_1^2','2.1*x_1^2','21/10*x_1^2'],
    ['1e-3^2','(1e-3)^2','1/1000000'],['2*n_12/(2*x_0)','2*n_12/(2*x_0)','2*n_12/(2*x_0)']
  ]) {
    d.keys('clear');d.type(input);
    assert.equal(d.view.draft,draft,input);
    assert.equal(d.keys('exec').ans,want,input);
    assert.equal(d.compute(input),want,input+' 粘贴');
  }
  assert.equal(d.compute('simplify(Ans-n_12/x_0)'),'0');
  d.keys('clear');d.type('2*x_12');
  assert.equal(d.keys('tpl:square').draft,'2*x_12^2');
  assert.equal(d.keys('undo').draft,'2*x_12');
  assert.equal(d.keys('redo','exec').ans,'2*x_12^2');
  d.keys('clear');d.type('x_12+1');
  assert.equal(d.keys('selectAll','tpl:square').draft,'(x_12+1)^2');
  assert.equal(d.keys('exec').ans,'(x_12+1)^2');
  assert.equal(d.compute('n_12:=7'),'7');
  d.type('n_12^2');assert.equal(d.keys('exec').ans,'49');
});

test('科学常数的符号、上下位置与单位标记沿用相同的点阵字形',async()=>{
  const d=await start();
  d.resize(320,240);
  assert.equal(constants.length,46);
  for(const [,key,symbol] of constants) {
    d.keys('clear','paste:phys('+key+')');
    const m=glyphs(d);
    assert.equal(text(m),symbol,key);
    assert.equal(m.length,key!=='atm' && [...symbol].length>1?2:1,key);
    if(m.length===2)assert.ok(m[0][2]<m[1][2] && m[0][4]>m[1][4],key);
    const [,top,,height]=hit(d,'caret');
    for(const c of m)assert.ok(c[2]-c[4]/2>=top && c[2]+c[4]/2<=top+height,key+' 常数下标被裁切');
    assert.equal(d.view.draft,'phys('+key+')');
    d.keys('clear','paste:2*phys('+key+')');
    assert.equal(text(glyphs(d)),'2'+symbol,key);
  }
});
