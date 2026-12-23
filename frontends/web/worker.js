/* All decisions, including hit testing, stay inside the C++ device. */
importScripts('bridge.js');
const file = async path=>{
  const response=await fetch(path,{cache:'no-cache'});
  if(!response.ok) throw Error(path+' 加载失败');
  return response.arrayBuffer();
};
let core,cas,dirty=false,prior='',loaded=false;
const decoder=new TextEncoder();
function restore(text) {
  const bytes=decoder.encode(text);
  if(bytes.length>2097152) return false;
  for(let pos=0;pos<bytes.length;pos+=65536) {
    const chunk=bytes.subarray(pos,pos+65536);
    core.memory().set(chunk,core.api.input());
    core.api.chunk(chunk.length,Number(!pos));
  }
  return Boolean(core.api.restore());
}
async function start({state,stats,width,height}) {
  const wasm=file('firmware.wasm');
  const engine=file('giac/giac.wasm');
  core=await self.createFirmware(await wasm,packet=>{
    if(!cas) throw Error('Giac 未就绪');
    return cas.evaluate(packet);
  },()=>{ if(!dirty) {postMessage({busy:true});dirty=true;} });
  if(!core.api.init(stats?1:0)) throw Error('固件插件初始化失败');
  const templates=JSON.parse(core.string(core.api.templates()));
  const frame=JSON.parse(core.call('event','',0,0,0,width,height));
  postMessage({frame,templates,starting:true});
  importScripts('giac/giac.js');
  cas=await self.giacRuntime(await engine,self.ArcGiac);
  let restored=true;
  if(state) {restored=restore(state); if(restored) prior=state;}
  loaded=true;
  postMessage({ready:true,restored});
}
self.onmessage=async ({data})=>{
  try {
    if(data.type==='start') {await start(data);return;}
    if(!loaded) return;
    const {key,x,y,flags,width,height,id,fromX,fromY,panel}=data;
    dirty=false;
    const frame=JSON.parse(core.call('event',key,x,y,flags,width,height,panel,fromX,fromY));
    if(dirty) cas.refresh(core);
    let state;
    if(key && key!=='dismiss' && !(key==='@tap' && flags===3)) {
      const current=core.string(core.api.state());
      if(current!==prior) {state=current;prior=current;}
    }
    postMessage({frame,state,id});
  } catch(error) {
    postMessage({fatal:String(error?.message||error).slice(0,180),started:loaded});
  }
};
