import {screen} from './screen.js';
import {keypad} from './keypad.js';
import {appLayout} from './app-layout.js';

class Registry {
  plugins=new Set();
  services=new Map();
  add(group,key,value) {
    const id=group+'/'+key;
    if(this.services.has(id)) throw Error('服务冲突 '+id);
    this.services.set(id,value);
  }
  use(...plugins) {
    for(const p of plugins) {
      if(p.api!==1||this.plugins.has(p.id)||p.needs?.some(dep=>!this.plugins.has(dep))) throw Error('插件无效 '+p.id);
      p.setup(this);
      this.plugins.add(p.id);
    }
  }
  mount(ui) {
    for(const [id,init] of this.services) if(id.startsWith('mount/')) init(ui);
  }
}

if(navigator.virtualKeyboard) navigator.virtualKeyboard.overlaysContent=true;
const store={
  read(key) {try{return localStorage.getItem('arc-lite.1.'+key);}catch{return null;}},
  write(key,value) {try{localStorage.setItem('arc-lite.1.'+key,value);return true;}catch{return false;}}
};
const layouts=['auto','joined','split','screen','app'];
const params=new URLSearchParams(location.search);
const fixed=/^(\d{3})x(\d{3})$/.exec(params.get('display'));
const display=document.getElementById('display'),loading=document.getElementById('loading'),
  startup=document.getElementById('startup'),cancel=document.getElementById('cancel');
const ui={
  device:document.getElementById('device'),options:{},state:null,templates:[],
  preference:fixed?'screen':params.get('layout')||store.read('layout')||'auto',
  get layer(){return this.state?.layer||'';},
  get field(){return this.state?.editing || this.state?.page==='statistics';},
  setLayout(mode,save=true) {
    if(!layouts.includes(mode)) mode='auto';
    if(save && fixed) {this.device.removeAttribute('data-fixed');display.style.removeProperty('height');}
    if(save) store.write('layout',mode);
    this.preference=mode;
    this.options.layout=mode==='auto'?(innerWidth>innerHeight*1.13 && innerHeight<730?'split':'joined'):mode;
    this.device.dataset.layout=this.options.layout;
    this.panel?.sync();
    if(this.measure)this.queue('');
  },
  press(key,{physical=false,shift=false}={}) {
    if(this.popout)return;
    if(key==='exit' && busy && performance.now()-started>160) {stop();return;}
    if(key==='layout') {this.panel.toggle();return;}
    if((key==='smallWindow'||key==='f5') && this.state?.page==='home'){this.smallWindow();return;}
    this.queue(key,(physical?1:0)+(shift?2:0));
  },
  smallWindow(){
    if(!this.state||!ready||active||queue.length||this.popout)return;
    if(window.name==='arc-lite-popup'){window.close();return;}
    if(saved && !store.write('session',saved)) {announce('浏览器无法保存当前会话');return;}
    const url=new URL(location.href);
    url.searchParams.delete('display');url.searchParams.set('layout','joined');
    const child=window.open(url.href,'arc-lite-popup','popup,width=426,height=846,resizable=yes');
    if(!child || child===window) {announce('请允许本站弹出小窗');return;}
    this.popout=child;
    this.device.inert=true;
    const overlay=document.createElement('button');
    overlay.id='resume';overlay.textContent='回到本页';
    overlay.onclick=()=>child.close();
    document.body.append(overlay);
    const watch=setInterval(()=>{
      if(!child.closed)return;
      clearInterval(watch);this.popout=null;overlay.remove();this.device.inert=false;
      saved=store.read('session')||saved;
      stop('已回到本页');
    },250);
  },
  paste(value){this.press('paste:'+value);},
  copy(cut) {
    const text=this.state.selected||this.state.draft;
    this.press(cut?'cut':'copy');
    return text;
  },
  queue(key,flags=0,x=0,y=0,fromX=-1,fromY=-1) {
    if(key==='') {
      if(queue.at(-1)?.key==='') return;
    } else if(key==='@tap' && [1,3,4].includes(flags) && queue.at(-1)?.flags===flags && queue.at(-1)?.key===key) queue.pop();
    if(key==='@drag' && queue.at(-1)?.key===key && queue.at(-1).fromX===fromX && queue.at(-1).fromY===fromY) {
      const prior=queue.pop();x+=prior.x;y+=prior.y;
    }
    if(queue.length>256) {announce('按键过快，请稍后再试');return;}
    queue.push({key,x,y,flags,fromX,fromY,id:++sequence});
    send();
  }
};
if(fixed) {
  ui.device.dataset.fixed='';
  ui.device.style.setProperty('--fixed-width',Math.max(240,Number(fixed[1]))+'px');
  display.style.height=Math.max(172,Number(fixed[2]))+'px';
}
let worker,ready=false,active=null,busy=false,started=0,timeout,spinner,toast,sequence=0;
let saved=store.read('session'),queue=[];
function announce(text,permanent=false) {
  clearTimeout(toast);
  startup.hidden=false;
  startup.querySelector('.ring').hidden=true;
  loading.textContent=text;
  if(!permanent)toast=setTimeout(()=>startup.hidden=true,2700);
}
function send() {
  if(!worker||!ready||active||!queue.length) return;
  active=queue.shift();
  started=performance.now();
  worker.postMessage({...active,...ui.measure(),panel:layouts.indexOf(ui.preference)});
  timeout=setTimeout(()=>stop('计算超过 18 秒，已恢复上次记录'),18000);
}
function stop(message='已停止，保留先前记录') {
  worker?.terminate();
  clearTimeout(timeout);clearTimeout(spinner);
  active=null;ready=false;busy=false;queue=[];
  ui.device.dataset.ready='false';
  ui.device.removeAttribute('data-busy');
  cancel.hidden=true;
  start(message);
}
function start(recovery='') {
  const current=new Worker('worker.js');
  worker=current;
  current.onerror=e=>{
    if(worker!==current) return;
    clearTimeout(timeout);clearTimeout(spinner);cancel.hidden=true;
    if(ready && !recovery) stop('计算线程中断，已重新启动');
    else announce('无法启动计算引擎，请检查站点文件后刷新。'+(e.message||''),true);
  };
  current.onmessage=({data})=>{
    if(current!==worker)return;
    if(data.fatal) {
      if(data.started && !recovery) stop('该运算无法完成，已保留上次记录');
      else announce('启动失败 · '+data.fatal,true);
      return;
    }
    if(data.templates) ui.templates=data.templates;
    if(data.busy) {
      busy=true;
      ui.device.dataset.busy='true';
      spinner=setTimeout(()=>{if(busy)cancel.hidden=false;},230);
      return;
    }
    if(data.ready) {
      ready=true;busy=false;clearTimeout(spinner);cancel.hidden=true;
      ui.device.removeAttribute('data-busy');
      if(!data.restored) announce('无法恢复已保存的数据，请检查浏览器存储');
      else if(recovery) announce(recovery);
      send();return;
    }
    if(!data.frame) return;
    if(data.starting) {
      startup.hidden=true;
    } else {
      if(active?.id!==data.id) return;
      clearTimeout(timeout);clearTimeout(spinner);
      cancel.hidden=true;busy=false;active=null;
      ui.device.removeAttribute('data-busy');
      if(data.state!==undefined && saved!==data.state) {
        if(!data.state) announce('记录超过容量，未能保存');
        else {
          saved=data.state;
          if(!store.write('session',saved)) announce('本次会话可用，但浏览器未能保存记录');
        }
      }
    }
    ui.state=data.frame;
    ui.device.dataset.layer=ui.layer;
    ui.device.dataset.page=ui.state.page;
    ui.device.dataset.ready=String(ready);
    ui.draw(ui.state);
    ui.panel.sync();
    const host=ui.state.host;
    if(host==='layout')ui.panel.toggle();
    else if(host.startsWith('layout:'))ui.setLayout(host.slice(7));
    else if(host==='copy' && ui.state.clipboard && navigator.clipboard)
      navigator.clipboard.writeText(ui.state.clipboard).catch(()=>{});
    send();
  };
  current.postMessage({type:'start',stats:params.get('statistics')!=='off',state:saved,...ui.measure()});
  ui.queue('');
}
cancel.addEventListener('click',()=>stop());
const plugins=new Registry();
plugins.use(screen,keypad,appLayout);
ui.setLayout(ui.preference,false);
plugins.mount(ui);
ui.panel.sync();
addEventListener('resize',()=>{if(ui.preference==='auto') ui.setLayout('auto',false);});
start();

if('serviceWorker' in navigator && params.get('offline')!=='off') {
  navigator.serviceWorker.register('./sw.js',{updateViaCache:'none'}).catch(()=>{});
}
