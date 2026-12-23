import {test} from 'node:test';
import assert from 'node:assert/strict';
import {device} from './host.mjs';
import {constants} from './cases.mjs';

const hits=(d,start)=>d.view.targets.filter(t=>t[4].startsWith(start));
const rows=d=>hits(d,'reuse:').map(t=>Number(t[4].split(':')[1]));
const texts=d=>d.view.commands.filter(b=>b[0]===2);
const label=(d,name)=>texts(d).find(b=>b[8]===name);
function inside(d) {
  for(const [x,y,w,h,key] of d.view.targets){
    assert.ok(x>=0 && y>=0 && w>0 && h>0 && x+w<=d.view.width && y+h<=d.view.height,
      d.view.page+' '+key+' '+JSON.stringify([x,y,w,h])+' in '+d.view.width+'x'+d.view.height);
  }
  let level=0;
  for(const cmd of d.view.commands) {
    if(cmd[0]===3)++level;
    if(cmd[0]===4)--level;
    assert.ok(level>=0 && level<=8);
  }
  assert.equal(level,0);
}
test('固定字号、紧凑输入、三轮短记录及键盘折叠后的真实可用空间',async()=>{
  const d=await device();
  d.keys('f1');
  for(let i=1;i<=40;++i)d.compute(i+'+100');
  const snap=d.snapshot(),asks=d.packets.length;
  const samples=[[320,240,0,3],[400,300,0,4],[390,456,4,6],[390,803,4,12],[1280,919,4,14],[1920,1080,4,17]];
  for(const [w,h,mode,minimum] of samples){
    d.resize(w,h,mode);inside(d);
    const sources=hits(d,'reuse:'),answers=hits(d,'detail:');
    assert.equal(d.view.width,w);assert.equal(d.view.height,h);
    assert.ok(sources.length>=minimum,w+'x'+h+' '+sources.length);
    assert.ok(answers.length===sources.length || (answers.length===sources.length+1 &&
      Number(answers[0][4].slice(7))===Number(sources[0][4].slice(6))-1));
    assert.equal(answers.at(-1)[5],'结果 140');
    for(const item of sources)assert.equal(item[3],mode===4?24:20);
    for(const item of answers)assert.equal(item[3],mode===4?26:22);
    assert.equal(label(d,'+')[4],15);
    const result=texts(d).find(b=>b[8]==='0' && b[2]===answers.at(-1)[1]+answers.at(-1)[3]/2);
    assert.equal(result[4],17);
    assert.equal(hits(d,'caret')[0][3],mode===4?31:26);
    assert.ok(d.view.targets.at(-1)[3]>=(mode===4?40:32));
    assert.equal(d.packets.length,asks);
    assert.equal(d.snapshot(),snap);
  }
  d.resize(320,240,0);
  for(const key of ['txt:1','txt:2','txt:3','txt:+','txt:4']) {
    const old=rows(d);d.keys(key);assert.deepEqual(rows(d),old);
  }
  const before=hits(d,'caret')[0][3];d.keys('tpl:frac');
  assert.ok(hits(d,'caret')[0][3]>before);
  assert.equal(label(d,'分母')[8],'分母');
  d.keys('clear','tpl:definite');assert.ok(hits(d,'caret')[0][3]>before);
  assert.equal(d.packets.length,asks);
});
test('长表达式、不同高度历史、滚动条与方向浏览均不会重算或丢稿',async()=>{
  const d=await device();d.keys('f1');
  for(const s of ['2+3','2/6','3+4','sqrt(8)','89*105','89*105','expand((x+1)^12)']) d.compute(s);
  const before=d.snapshot(),asks=d.packets.length;
  assert.ok(hits(d,'panNext:').length);
  d.pick('向右查看');assert.equal(d.view.page,'cas');
  assert.ok(hits(d,'panPrev:').length);
  d.keys('right','end');assert.equal(hits(d,'panNext:').length,0);
  d.keys('left');assert.ok(hits(d,'panNext:').length);
  d.keys('exit');assert.equal(d.view.editing,true);
  let prev=rows(d)[0];
  for(let k=0;k<6 && prev>0;k++) {
    d.emit('@drag',0,0,30,100,85);
    const now=rows(d)[0];
    assert.ok(now<prev,prev+'→'+now);prev=now;
  }
  assert.equal(prev,0);
  const rail=hits(d,'tapeRail')[0];
  d.emit('@tap',0,rail[0]+2,rail[1]+rail[3]-1);
  assert.equal(rows(d).at(-1),6);
  for(let i=0;i<14;++i){
    d.keys('up');
    assert.ok(rows(d).includes(6-Math.floor(i/2)));
    assert.equal(d.view.editing,false);
    inside(d);
  }
  assert.equal(d.snapshot(),before);
  assert.equal(d.packets.length,asks);
  d.keys('exec');assert.equal(d.view.draft,'2+3');
  d.keys('clear','paste:x+7');
  const topBefore=rows(d)[0];
  d.emit('@drag',0,0,60,80,60);
  assert.equal(d.view.draft,'x+7');assert.equal(rows(d)[0],topBefore-1);
  d.keys('txt:1');assert.equal(d.view.draft,'x+71');assert.equal(rows(d).at(-1),6);
  d.keys('clear','exec');assert.equal(d.view.count,7);
  assert.equal(d.view.draft,'expand((x+1)^12)');
});
test('两栏常数的键盘焦点、触摸、类别滚动与 46 项编号',async()=>{
  const d=await device();
  d.keys('f1','f3','exec');
  for(const [w,h] of [[240,180],[240,320],[320,240],[640,480],[1280,920]]) {
    d.resize(w,h);inside(d);
    assert.equal(hits(d,'category:').length,5);
    assert.ok(hits(d,'constant:').length>=4);
    assert.ok(hits(d,'category:')[0][0]+hits(d,'category:')[0][2]<hits(d,'constant:')[0][0]);
    d.pick('原子与原子核常数');d.keys('up');inside(d);
    assert.ok(hits(d,'constant:').some(t=>t[5]==='τ 子质量'));
    d.keys('left');assert.equal(d.view.page,'constantGroups');
    d.keys('right');assert.ok(hits(d,'constant:').some(t=>t[5]==='τ 子质量'));
    d.keys('exit','home');
  }
  d.resize(320,240);d.keys('down','right','down','exit','exec','exec');
  assert.equal(d.view.draft,'phys(muB)');
  let i=0,last=-1;
  for(const [group,key] of constants) {
    if(group!==last){i=0;last=group;}
    d.keys('clear','f3','exec','txt:'+(group+1),'txt:'+'1234567890ABCDEFG'[i++]);
    assert.equal(d.view.draft,'phys('+key+')');
  }
  d.keys('clear','f3','exec');d.pick('真空光速');assert.equal(d.view.draft,'phys(c)');
  d.keys('clear','f3','exec');d.emit('@drag',0,0,-60,30,50);assert.equal(d.view.page,'constantGroups');
  assert.ok(hits(d,'constant:').some(t=>t[5]==='质子质量'));
  d.emit('@drag',0,0,-30,200,50);assert.equal(d.view.page,'constants');
  d.keys('exec');assert.equal(d.view.draft,'phys(mn)');
});
test('设置名称和值独立绘制，所有值的右沿统一且可识别面板布局',async()=>{
  const d=await device();d.keys('f4');
  for(const [width,height,panel] of [[240,320,3],[320,240,1],[390,456,4],[1280,960,4]]) {
    d.resize(width,height,panel);
    for(const end of ['home','end']) {
      d.keys(end);inside(d);
      const edges=[];
      for(const item of hits(d,'pick:')) {
        const [name,value]=item[5].split('  ');
        if(!value)continue;
        const left=label(d,name),right=texts(d).find(b=>b[8]===value && b[2]===left?.[2]);
        assert.ok(left && right,name+' '+value);
        assert.notEqual(left[5],right[5]);
        assert.equal(left[2],right[2]);
        assert.ok(left[1]+left[3]<right[1]);
        edges.push(right[1]+right[3]);
        if(name==='面板布局' && panel===4)assert.equal(value,'大屏 APP');
      }
      assert.equal(new Set(edges).size,1);
    }
  }
  d.keys('home','exec');assert.equal(d.view.page,'choices');
  d.keys('down','exec');assert.equal(label(d,'单行输入')[8],'单行输入');
  d.keys('down','exec','down','exec');assert.ok(label(d,'专业'));
});
test('触控热区覆盖和嵌套裁剪在横屏、竖屏和大屏下有效',async()=>{
  const d=await device();
  for(const [w,h] of [[240,180],[320,240],[240,320],[390,456],[844,210],[1280,780]]) {
    d.resize(w,h);d.keys('menu');inside(d);
    for(const path of [['f1'],['f1','f2'],['f1','f1','txt:2','exec','f3'],['f2'],['f3'],['f4'],['f6']]){
      d.keys('menu',...path);inside(d);
    }
    d.keys('menu','f1');d.compute('eye(12)');d.keys('f5','exec');inside(d);
    d.keys('down','right');inside(d);
  }
});

test('历史列表只装配可见条目，浏览和删除不会改变数学状态',async()=>{
  const d=await device();
  d.keys('f1');
  for(let i=0;i<105;++i) d.compute(i+'+100');
  assert.equal(d.view.count,100);
  const asks=d.packets.length;
  d.keys('f5','end');
  assert.ok(d.view.targets.length<25);
  assert.equal(hits(d,'pick:').at(-1)[5],'5+100');
  d.keys('exec');assert.equal(d.view.page,'detail');
  d.keys('delete');assert.equal(d.view.count,99);
  assert.equal(hits(d,'pick:').at(-1)[5],'6+100');
  d.keys('home','f3');
  assert.equal(d.view.draft,'104+100');
  assert.equal(d.view.ans,'204');
  assert.equal(d.packets.length,asks);
});

test('数学轴、上下限、分数线和高阶脚本有独立净空，触控区含外缘',async()=>{
  const d=await device();
  d.keys('f1');
  for(const [w,h,panel] of [[320,240,0],[390,456,4],[1280,800,4]]) {
    d.resize(w,h,panel);
    const formula=()=>hits(d,'caret')[0];
    const baseline=formula()[3];
    const heights={};
    for(const name of ['frac','definite','indefinite','diff','higher','partial','sum','prod','root','limit']){
      d.keys('clear','tpl:'+name);
      heights[name]=formula()[3];inside(d);
      assert.ok(heights[name]>=baseline,name);
      const strokes=d.view.commands;
      const begin=strokes.findLastIndex(c=>c[0]===3);
      const end=strokes.findLastIndex(c=>c[0]===4);
      const content=strokes.slice(begin+1,end);
      const [,x,y,width,height]=strokes[begin];
      for(const c of content) {
        if(c[0]===1)assert.ok(Math.min(c[2],c[4])>=y && Math.max(c[2],c[4])<y+height,name+' 的笔画被裁剪');
        if(c[0]===2)assert.ok(c[2]-c[4]/2>=y-1 && c[2]+c[4]/2<=y+height+1,name+' 的字形超出输入框');
      }
    }
    assert.ok(heights.frac>=44 && heights.frac<=54);
    assert.ok(heights.definite>=66 && heights.definite<=82);
    assert.ok(heights.indefinite>=38 && heights.indefinite<=50);
    assert.ok(heights.diff>=38 && heights.partial>=38 && heights.higher>heights.diff+10);
    assert.ok(heights.sum>=58 && heights.prod>=58);
    d.keys('clear','tpl:frac','txt:2','down','txt:6');
    const [x,y,width,height]=formula();
    const digits=texts(d).filter(t=>t[2]>=y && t[2]<y+height && ['2','6'].includes(t[8]));
    assert.equal(digits.length,2);
    assert.ok(digits[1][2]-digits[0][2]>=22);
    for(const c of digits)assert.ok(c[4]>=16);
    d.emit('@tap',2,digits[0][1],digits[0][2]);assert.equal(d.view.selected,'2');
    d.emit('@tap',2,digits[1][1],digits[1][2]);assert.equal(d.view.selected,'6');
    d.keys('clear','tpl:definite','txt:x','right','txt:x','right','txt:0','right','txt:4');
    const [fx,fy,fw,fh]=formula();
    const bounds=texts(d).filter(t=>t[2]>=fy && t[2]<fy+fh);
    const low=bounds.find(c=>c[8]==='0'),high=bounds.find(c=>c[8]==='4');
    assert.ok(low[2]-high[2]>=50);
    d.emit('@tap',2,low[1]+1,low[2]);assert.equal(d.view.selected,'0');
    d.emit('@tap',2,high[1]+1,high[2]);assert.equal(d.view.selected,'4');
    const key=d.view.targets.find(c=>c[5]==='计算');
    assert.ok(key[3]>=(panel===4?40:32));
    d.emit('@tap',0,key[0]+key[2]-2,key[1]+key[3]-1);
    assert.equal(d.view.ans,'8');
    assert.equal(d.view.draft,'');
  }
});
test('模式设置需确认，取消无副作用，面板布局和系统键盘使用选择页',async()=>{
  const d=await device();
  d.keys('f4');
  assert.doesNotMatch(d.label(),/减小|增大/);
  const original=d.snapshot();
  const titles=['输入方式','操作模式','角度单位','计算数域','结果显示','显示有效位数','数值求解精度','面板布局','低功耗模式','系统自带键盘'];
  for(let i=0;i<titles.length;i++) {
    d.keys('txt:'+(i+1)%10);
    assert.equal(d.view.page,'choices',titles[i]);assert.match(d.label(),new RegExp(titles[i]));
    assert.ok(hits(d,'pick:').length>=2);
    assert.doesNotMatch(d.label(),/减小|增大/);
    inside(d);
    const selected=hits(d,'pick:').find(t=>t[6]&2);
    assert.ok(selected && selected[6]===3);
    d.keys('down');
    const focused=hits(d,'pick:').find(t=>t[6]&1);
    assert.ok(focused && focused[4]!==selected[4] && !(focused[6]&2));
    d.keys('f2');assert.equal(d.view.page,'settings');
    assert.equal(d.snapshot(),original);
  }
  d.keys('home','right','exec');assert.match(d.label(),/操作模式/);
  d.pick('专业');assert.ok(d.view.expert);assert.equal(d.view.page,'settings');
  d.keys('txt:1','txt:2');assert.ok(d.view.linear);
  d.keys('txt:3','txt:2');assert.ok(d.view.degree);
  d.keys('txt:4','txt:2');assert.equal(d.run('sqrt(-1)').split('\n')[0],'=i');
  d.keys('txt:5','txt:2');assert.ok(d.view.approx);
  d.keys('txt:6','txt:8');assert.match(d.run('1/3'),/0\.3{50}$/);
  d.keys('txt:7','txt:5');assert.equal(d.run('approx(pi)').split('\n')[0].length,82);
  d.keys('txt:8','txt:5');assert.equal(d.view.host,'layout:app');
  d.keys('txt:9','txt:2');assert.equal(d.view.lowPower,true);
  d.keys('f6','txt:2');assert.equal(d.view.ime,false);
  const next=await device();assert.ok(next.restore(d.snapshot()));
  assert.ok(next.view.lowPower && next.view.expert && next.view.linear && next.view.degree);
  assert.equal(next.view.ime,false);
});
test('容量子页可增减、键入和取消，截断历史前必须确认',async()=>{
  const d=await device();
  d.keys('f1');
  for(let i=1;i<=12;++i)d.compute(i+'+1');
  d.keys('settings','end','up','up','up','exec');assert.equal(d.view.page,'capacity');
  const original=d.snapshot();
  d.keys('left','down','right');assert.match(d.label(),/90.*11/);
  d.keys('exit');assert.equal(d.snapshot(),original);
  d.keys('exec','txt:5','exec');assert.equal(d.view.page,'confirm');assert.match(d.label(),/7 条计算/);
  d.keys('exit');assert.equal(d.view.count,12);
  d.keys('exec','exec');assert.equal(d.view.count,5);assert.equal(d.view.ans,'13');
  d.keys('menu','f1','f5','end','exec','f1');assert.equal(d.view.draft,'8+1');
});
