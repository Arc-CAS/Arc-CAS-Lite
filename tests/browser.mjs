import assert from 'node:assert/strict';
import {mkdir} from 'node:fs/promises';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {serve} from '../tools/serve.mjs';

const {chromium,firefox,webkit}=await import(process.env.PLAYWRIGHT_MODULE||'playwright');
const kind=process.env.BROWSER||'chromium';
const launcher={chromium,firefox,webkit}[kind];
if(!launcher)throw Error('BROWSER 可选 chromium、firefox、webkit');
const browser=await launcher.launch({headless:true,executablePath:process.env.CHAT_TEST_BROWSER||undefined});
const site=await serve(0);
const origin='http://127.0.0.1:'+site.address().port;
const pictures='build/browser-'+kind;
await mkdir(pictures,{recursive:true});
const failures=[];
async function create(options={}) {
  const context=await browser.newContext({viewport:{width:1120,height:860},...options});
  const page=await context.newPage();
  page.on('pageerror',e=>failures.push(e.message.slice(0,200)));
  page.on('console',m=>{if(m.type()==='error')failures.push(m.text().slice(0,200));});
  page.on('request',req=>{
    const url=new URL(req.url());
    if(['http:','https:'].includes(url.protocol) && url.origin!==origin)failures.push('非本机请求 '+url.hostname);
  });
  page.setDefaultTimeout(9000);
  const root=page.locator('#device');
  const wait=async name=>page.waitForSelector('#device[data-ready="true"][data-page="'+name+'"]',{state:'attached'});
  const show=async text=>page.waitForFunction(t=>document.querySelector('#readout').textContent===t,text);
  const snap=async (name,full=false)=>{
    await page.waitForTimeout(90);
    await (full?page:page.locator('#display')).screenshot({path:pictures+'/'+name+'.png'});
  };
  const click=async command=>page.locator('#touch button[data-action="'+command+'"]').first().click();
  const panel=async command=>{
    await page.locator('#pad .key[data-key="'+command+'"]').first().click();
  };
  async function keys(...commands){for(const key of commands) await page.keyboard.press(key);}
  const type=async s=>page.keyboard.type(s);
  const soft=async name=>page.locator('#touch button[aria-label="'+name+'"]').last().click();
  const open=async (url='/?offline=off')=>{
    await page.goto(url.startsWith('file:')?url:origin+url);
    await wait('home');
  };
  return {context,page,root,wait,show,snap,click,panel,keys,type,soft,open};
}

async function desktop() {
  const {context,page,root,open,wait,show,snap,click,panel,keys,type,soft}=await create();
  await open();
  await snap('home',true);
  const box=await root.boundingBox();
  assert.ok(box.y>=0 && box.height+box.y<=860.5,JSON.stringify(box));
  if(kind==='chromium') {
    const opened=page.waitForEvent('popup');
    await soft('小窗');
    const child=await opened;
    await child.waitForSelector('#device[data-ready="true"]');
    await child.keyboard.press('1');await child.keyboard.type('p:=19');await child.keyboard.press('Enter');
    await child.waitForFunction(()=>document.querySelector('#readout').textContent==='19');
    await child.close();
    await page.waitForSelector('#resume',{state:'detached'});
    await wait('home');
    await keys('1');await type('p+1');await keys('Enter');await show('20');
    await keys('F9');await wait('home');
    await page.evaluate(()=>localStorage.removeItem('arc-lite.1.session'));
    await page.reload();await wait('home');
  }
  await panel('f1');await wait('cas');await snap('cas');
  await panel('f3');await wait('vars');await panel('txt:1');await wait('constantGroups');
  await panel('txt:1');await wait('constants');await panel('txt:3');await wait('cas');
  await show('phys(c)');await panel('clear');
  await panel('tpl:frac');await panel('txt:2');await keys('ArrowDown');await panel('txt:6');await panel('exec');
  await show('1/3');
  await panel('toggle');await show('0.333333333333');
  await panel('txt:*');await panel('txt:3');await panel('exec');await show('1');
  await panel('toggle');
  await keys('F1');await wait('groups');await soft('解方程');await wait('tasks');
  await soft('解方程');await wait('guide');await keys('F3');await show('x^2-5*x+6=0');await snap('guide');
  await type('x^2-5*x+4=0');await keys('Enter','Enter');await wait('cas');await show('[1,4]');
  await keys('F2');await wait('templates');
  await page.locator('[aria-label="定积分"]').first().hover();await snap('templates');
  await soft('定积分');await wait('cas');
  await keys('x','ArrowRight','x','ArrowRight','0','ArrowRight','4');await show('integrate(x,x,0,4)');await snap('natural');
  await keys('Enter');await show('8');
  await keys('F5');await wait('history');await keys('Enter');await wait('detail');
  await keys('F1');await wait('cas');await keys('F10');
  await type('a:=x^2');await keys('Enter');await show('x^2');
  await type('assume(x,positive)');await keys('Enter');await show('x');
  await type('diff(a,x)');await keys('Enter');await show('2*x');
  await type('solve(a=4,x)');await keys('Enter');await show('[2]');
  await type('clear(x)');await keys('Enter');await show('x');
  await type('solve(a=4,x)');await keys('Enter');await show('[-2,2]');
  await type("ode(y''+y=0,y,x,0,1)");await keys('Enter');await show('sin(x)');
  await snap('ode');
  await keys('F9','2');await wait('graph');
  await type('x+2');await keys('F2');await type('sin(x)');await keys('F1');await wait('plot');
  await snap('plot');await keys('F6','3');await wait('analysisResult');await snap('intersection');
  await keys('F1');await wait('plot');await snap('marked');
  await keys('F4','ArrowRight','F6');await wait('coordinates');await snap('coordinates');
  await keys('F9','3');await wait('statistics');
  await page.evaluate(()=>{
    const data=new DataTransfer();data.setData('text/plain','1\t3\t2\n2\t5\t1\n3\t7\t2\n4\t9\t3');
    const event=new Event('paste',{bubbles:true,cancelable:true});
    Object.defineProperty(event,'clipboardData',{value:data});
    document.dispatchEvent(event);
  });
  await page.waitForSelector('[aria-label="F4 3"]');
  await snap('statistics');
  await keys('F1','1');await wait('report');await page.waitForSelector('[aria-label="平均值   11/4"]');
  await keys('F6');await wait('chart');await snap('box');
  await keys('Escape','Escape','F2','1');await wait('report');
  await page.waitForSelector('[aria-label="a   1"]');await page.waitForSelector('[aria-label="b   2"]');
  await snap('regression');await keys('F6');await wait('chart');await snap('chart');
  await keys('F9','1');await wait('cas');await type('a+3');await show('a+3');
  await page.reload();await wait('home');await keys('1');await wait('cas');await show('a+3');
  await keys('Enter');await show('x^2+3');
  await keys('F9','3');await wait('statistics');await page.waitForSelector('[aria-label="Y4 9"]');
  await keys('F9','2');await wait('graph');await click('drawings');await wait('drawings');await keys('Enter');await wait('plot');
  await keys('F9','4');await wait('settings');await keys('F6','F9','1');
  await wait('cas');await page.waitForSelector('#pad .key[data-key=shift]');
  await panel('shift');await page.waitForSelector('[data-layer=shift]');
  await panel('txt:7');await show('integrate(□,□)');
  await keys('F10');
  await context.close();
  console.log('✓ 面板、引导、自然书写、假设、ODE、图形、统计、恢复');
}

async function mobile() {
  const {context,page,open,wait,show,snap,keys,click}=await create({hasTouch:true,viewport:{width:390,height:844}});
  await open('/?layout=app&offline=off');
  const button=async command=>page.locator('#app-keyboard [data-command="'+command+'"]').first().tap();
  const tab=async id=>page.locator('[data-tab="'+id+'"]').tap();
  const tap=async command=>page.locator('#touch [data-action="'+command+'"]').first().tap();
  await button('txt:1');await wait('cas');await tab('templates');
  assert.equal(await page.locator('#app-keyboard .app-template').count(),24);
  await snap('phone-templates',true);
  await page.locator('#app-keyboard [data-template=definite]').tap();
  for(const key of ['txt:x','right','txt:x','right','txt:0','right','txt:4'])await button(key);
  await show('integrate(x,x,0,4)');await snap('phone',true);
  await button('exec');await show('8');
  await tab('letters');await button('case');await button('txt:A');await show('A');
  await tab('tools');await button('txt::=');await tab('basic');await button('txt:9');await button('exec');await show('9');
  await page.locator('.app-fold').tap();await page.waitForSelector('[data-folded]');
  await page.locator('.app-fold').tap();await page.setViewportSize({width:844,height:390});
  await snap('wide',true);
  await tap('menu');await wait('home');
  await tap('go:graph');await wait('graph');await tap('sample');await tap('exec');await wait('plot');
  await page.waitForSelector('[data-context=plot]');await snap('wide-plot',true);
  await button('menu');await wait('home');await tap('layout');
  await page.waitForSelector('#pad:visible');
  await page.setViewportSize({width:390,height:844});
  await keys('1');await wait('cas');await click('compact');await wait('keyboard');
  await tap('txt:7');await show('7');await tap('exit');await keys('Enter');await show('7');
  await context.close();
  console.log('✓ 大屏 APP、四组键盘、触摸、折叠与横屏');
}

async function small() {
  const {context,page,open,wait,keys,snap}=await create();
  for(const [w,h] of [[320,240],[240,320]]) {
    await open('/?display='+w+'x'+h+'&offline=off');
    const b=await page.locator('#display').boundingBox();
    assert.equal(b.width,w);assert.equal(b.height,h);
    await keys('1','F2');await wait('templates');await snap('small-'+w);
    await keys('Escape','F1','3','5','F3');await wait('guide');await snap('small-guide-'+w);
  }
  await open('/?display=320x240&statistics=off&offline=off');
  await keys('3');await wait('settings');await context.close();
  console.log('✓ 320×240、240×320、可选统计');
}

async function layout() {
  const {context,page,open,wait,keys,show,type,snap,click,soft}=await create({viewport:{width:1080,height:840}});
  const sources=()=>page.locator('#touch [data-action^="reuse:"]').count();
  const answers=()=>page.locator('#touch [data-action^="detail:"]').count();
  const record=async (expr,answer)=>{
    await type(expr);await keys('Enter');await show(answer);
  };
  await open('/?display=320x240&offline=off');
  await keys('1');await wait('cas');
  await snap('start-320');
  for(let i=11;i<19;++i)await record(i+'*7',String(i*7));
  assert.equal(await sources(),3);assert.equal(await answers(),3);
  await snap('history-320');
  const track=await page.locator('#touch [data-action=tapeRail]').boundingBox();
  await page.mouse.move(track.x+3,track.y+track.height-3);
  await page.mouse.down();await page.mouse.move(track.x+3,track.y+2,{steps:6});await page.mouse.up();
  await page.waitForSelector('[data-action="reuse:0"]');
  await page.mouse.move(track.x+3,track.y+3);await page.mouse.down();
  await page.mouse.move(track.x+3,track.y+track.height-3,{steps:6});await page.mouse.up();
  await page.waitForSelector('[data-action="reuse:7"]');
  await keys('ArrowUp','ArrowUp','ArrowUp','ArrowUp','ArrowUp','ArrowUp','ArrowUp');
  await page.waitForSelector('[data-action="reuse:4"]');
  await snap('browse-320');
  await keys('Escape');
  await record('sqrt(8)','2*sqrt(2)');
  await record('2/6','1/3');
  await snap('mixed-320');
  for(const [name,source] of [['fraction','2/6'],['integral','integrate(sin(x),x,0,pi)'],
      ['derivative','diff(x^3,x,2)'],['sum','sum(k^2,k,1,10)'],['product','prod(k,k,1,6)']]){
    await keys('F10');await type(source);await keys('End');
    await page.waitForFunction(()=>document.querySelector('#readout').textContent.includes(')')||document.querySelector('#readout').textContent==='2/6');
    await snap('formula-'+name);
  }
  await keys('F10');
  await type('expand((x+1)^12)');await keys('Enter');
  await page.waitForSelector('[aria-label="向右查看"]');
  await soft('向右查看');await page.waitForSelector('[aria-label="向左查看"]');
  await snap('horizontal-320');
  await keys('F3','Enter');await wait('constantGroups');await snap('constants-320');
  await keys('ArrowDown','ArrowDown','ArrowRight','ArrowUp');await wait('constants');
  await page.waitForSelector('[aria-label="τ 子质量"]');
  await snap('constants-end');
  await keys('Escape');await wait('constantGroups');
  await keys('Enter','Enter');await wait('cas');await show('phys(mtau)');
  await keys('F10','F9','4');await wait('settings');await snap('settings-320');
  await keys('Enter');await wait('choices');await snap('settings-input');
  await keys('ArrowDown');
  await page.waitForSelector('[aria-label="单行输入"][aria-current="true"][aria-pressed="false"]');
  await page.waitForSelector('[aria-label="自然书写"][aria-pressed="true"]');
  await keys('Escape');await wait('settings');
  await page.waitForSelector('[aria-label="输入方式  自然书写"]');
  await keys('2','2');await wait('settings');await page.waitForSelector('[aria-label="操作模式  专业"]');
  await keys('2','1','6');await wait('choices');await snap('settings-digits');
  await keys('Escape','End');await snap('settings-end');
  await keys('ArrowUp','ArrowUp','ArrowUp','Enter');await wait('capacity');await snap('settings-capacity');
  await keys('Escape');
  await open('/?display=240x320&offline=off');
  await keys('1','F3','Enter');await wait('constantGroups');await snap('constants-240');
  await click('category:2');await wait('constants');await snap('constants-240-right');
  await keys('F9','4');await wait('settings');await snap('settings-240');
  await page.setViewportSize({width:390,height:844});
  await open('/?layout=app&offline=off');
  await keys('1');await wait('cas');
  for(let i=20;i<44;++i)await record(i+'+7',String(i+7));
  const short=await sources();
  assert.ok(short>=6,'展开键盘后需要保留多轮历史');
  const height=async()=> (await page.locator('#touch [data-action^="reuse:"]').last().boundingBox()).height;
  const before=await height();
  await snap('phone-history',true);
  await page.locator('.app-fold').click();
  await page.waitForFunction(n=>document.querySelectorAll('#touch [data-action^="reuse:"]').length>=n+6,short);
  const tall=await sources();
  await snap('phone-folded',true);
  assert.ok(Math.abs((await height())-before)<1.1,'折叠键盘不应放大历史字体');
  await page.setViewportSize({width:1280,height:960});
  await page.waitForFunction(count=>document.querySelectorAll('#touch [data-action^="reuse:"]').length>count, tall);
  const wide=await sources();
  assert.ok(Math.abs((await height())-before)<1.1,'桌面大屏不应改变行高');
  await snap('wide-history',true);
  await keys('F9','4');await wait('settings');await snap('wide-settings',true);
  await keys('F9','1','F3','Enter');await wait('constantGroups');await snap('wide-constants',true);
  console.log('✓ 历史布局 · 320×240 3 轮，手机',short,'→',tall,'轮，1280×960',wide,'轮');
  await context.close();
}

async function notation() {
  const {context,page,open,wait,keys,soft,click,show,type,snap}=await create();
  await open('/?display=320x240&offline=off');await keys('1');await wait('cas');
  await soft('运算');await wait('groups');await snap('catalog-320');
  await keys('ArrowDown');await snap('catalog-next');
  await keys('Escape','F3');await wait('vars');await snap('variables-320');
  await keys('Escape');await wait('cas');
  const label=()=>page.locator('#touch [data-action="detail:0"]').getAttribute('aria-label');
  await type('solve(tan(x)*tan(5x)=0,x)');await snap('periodic-input');
  await keys('Enter');await page.waitForSelector('[data-action="detail:0"]');
  assert.match(await label(),/n₀.*n₁.*n₂.*n₃.*n₄/);
  await snap('periodic-result');
  await soft('向右查看');await page.waitForSelector('[aria-label="向左查看"]');
  await snap('periodic-pan');
  await keys('F5');await wait('history');await keys('Enter');await wait('detail');
  await snap('periodic-detail');await keys('Escape');await wait('history');
  await keys('F4');await wait('confirm');await keys('Enter');await wait('cas');
  await type('solve(sin(x)=0,x)');await keys('Enter');await show('[n_0*pi]');
  assert.equal(await label(),'结果 [n₀π]');
  await type('2*x_12*pi+sin(x)*cos(x)');await show('2*x_12*pi+sin(x)*cos(x)');
  await snap('indices-320');await keys('F10');
  await click('detail:0');await wait('detail');
  assert.equal(await label(),'结果 [n₀π]');
  await keys('Escape');await wait('cas');
  await type('2*x_12^2');await show('2*x_12^2');
  await keys('Enter');await page.waitForSelector('[data-action="detail:1"]');
  await show('2*x_12^2');
  await context.close();console.log('✓ 自然书写、周期解、列表和带下标底数');
}

async function cancellation() {
  const {context,page,open,wait,keys,show,type}=await create();
  await open();
  await keys('1');await type('v:=11');await keys('Enter');await show('11');
  const formula='sum(sin(k)/k,k,1,7000)';
  await type(formula);await show(formula);
  assert.ok(await page.locator('#readout').textContent());
  // A real, large finite symbolic sum keeps the engine occupied long enough
  // to exercise worker termination without relying on fabricated answers.
  await keys('Enter');
  await page.waitForSelector('#cancel:visible');
  await page.locator('#cancel').click();
  await wait('home');
  await keys('1');await wait('cas');await show(formula);
  await keys('F10');await type('v+Ans');await keys('Enter');await show('22');
  await context.close();
  console.log('✓ 中断真实运算，恢复变量、Ans 和原稿');
}

async function offline() {
  const {context,page,open,wait,keys,show,type}=await create();
  await open('/');
  await page.evaluate(async()=>{await navigator.serviceWorker.ready;});
  await page.waitForFunction(()=>!!navigator.serviceWorker.controller);
  await keys('1');await type('v:=7');await keys('Enter');await show('7');
  // Disconnect the origin itself. Some WebKit drivers abort navigation
  // before the service worker can respond when setOffline(true) is used.
  await new Promise(resolve=>{site.close(resolve);site.closeAllConnections();});
  await page.reload();await wait('home');await keys('1');await type('v^2');await keys('Enter');await show('49');
  await context.close();
  console.log('✓ 离线缓存与重载后变量');
}

async function portable() {
  const {context,open,keys,show,type}=await create();
  if(kind!=='webkit')await context.setOffline(true);
  await open(pathToFileURL(resolve('dist/Arc-Lite-v0.0.7.html')).href);
  await keys('1');await type('int(x,x,0,4)');await keys('Enter');await show('8');
  await context.close();console.log('✓ 断网双击单文件');
}
try {
  const tests={desktop,mobile,small,layout,notation,cancellation,offline,portable};
  for(const name of (process.env.ONLY||'desktop,mobile,small,layout,notation,cancellation,offline').split(',')) await tests[name]();
  assert.deepEqual(failures,[]);
} catch(e) {
  console.error('浏览器异常',failures);
  for(const context of browser.contexts()) for(const page of context.pages()) {
    await page.screenshot({path:pictures+'/failed.png'});
    console.error(await page.locator('#device').getAttribute('data-page'),await page.locator('#readout').textContent(),
      await page.locator('#loading').textContent());
  }
  throw e;
} finally {
  await browser.close();site.close();
}
