import fs from 'node:fs';
import vm from 'node:vm';
import {webcrypto} from 'node:crypto';
import {fileURLToPath} from 'node:url';
import '../frontends/web/bridge.js';

const web = fileURLToPath(new URL('../frontends/web/',import.meta.url));

export async function host(monitor) {
  const source = fs.readFileSync(web+'giac/giac.js','utf8');
  const context={
    console,TextDecoder,TextEncoder,Buffer,WebAssembly,performance,
    crypto:webcrypto, setTimeout,clearTimeout, self:{location:{href:'file://'+web}},
    importScripts(){throw Error('测试不加载外部脚本');}
  };
  vm.runInNewContext(source,context,{filename:'giac.js',displayErrors:false});
  const runtime=await globalThis.giacRuntime(fs.readFileSync(web+'giac/giac.wasm'),context.self.ArcGiac);
  const giac=runtime.evaluate;
  const core=await globalThis.createFirmware(fs.readFileSync(web+'firmware.wasm'),giac,monitor);
  return {...core,giac,heap:runtime.capacity,top:runtime.top,refresh:force=>runtime.refresh(core,force),run:s=>core.call('evaluate',s)};
}


export async function device({statistics=true,width=320,height=240,panel=0}={}) {
  const packets=[];
  const core=await host(s=>packets.push(s));
  if(!core.api.init(+statistics)) throw Error('固件装配失败');
  const handle={
    ...core, packets,
    emit(key,flags=0,x=0,y=0,fromX=-1,fromY=-1) {
      const frame=JSON.parse(core.call('event',key,x,y,flags,width,height,panel,fromX,fromY));
      this.view=frame;
      return frame;
    },
    keys(...keys) { for (let key of keys) this.emit(key); return this.view; },
    type(s) {for(const c of s)this.emit('txt:'+c,1);return this.view;},
    compute(s) { this.keys('clear','paste:'+s,'exec');return this.view.warning?'!'+this.view.notice:this.view.last;},
    pick(label) {
      const match=this.view.targets.find(t=>t[5]===label);
      if(!match) throw Error('页面 '+this.view.page+' 缺少 '+label);
      return this.emit('@tap',0,Math.floor(match[0]+match[2]/2),Math.floor(match[1]+match[3]/2));
    },
    snapshot(){return core.string(core.api.state());},
    restore(text) {
      const bytes=new TextEncoder().encode(text);
      for(let pos=0;pos<bytes.length;pos+=65536) {
        const chunk=bytes.slice(pos,pos+65536);
        core.memory().set(chunk,core.api.input());
        core.api.chunk(chunk.length,+!pos);
      }
      const success=core.api.restore();
      this.emit('');
      return !!success;
    },
    label() { return this.view.commands.filter(x=>x[0]===2).map(x=>x[8]).join(' '); },
    resize(w,h,mode=panel) { width=w;height=h;panel=mode;return this.emit(''); }
  };
  handle.emit('');
  return handle;
}
