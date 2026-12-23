// Thin ABI bridge shared by the static worker and Node integration tests.
(function(global) {
  const enc = new TextEncoder(), dec = new TextDecoder('utf-8', {fatal:true});
  // caseval retains its own input/output history. Replace just that engine
  // instance at a transaction boundary. The C++ session remains authoritative.
  global.giacRuntime = async function(bytes,load) {
    const compiled=await WebAssembly.compile(bytes);
    const make=()=>{
      let instance,failed;
      const module={
        worker:true,noInitialRun:true,TOTAL_MEMORY:64*1024*1024,
        print(){},printErr(){},onAbort:message=>{failed=String(message);},
        instantiateWasm(imports,receive) {
          const engine=new WebAssembly.Instance(compiled,imports);
          receive(engine,compiled);
          return engine.exports;
        },
        onRuntimeInitialized(){instance=module.cwrap('caseval','string',['string']);}
      };
      load(module);
      if(failed || !instance || !instance('version()').toLowerCase().includes('giac')) throw Error('Giac 加载失败');
      return {instance,module};
    };
    let active=make();
    // Address exported as DYNAMICTOP_PTR by the SHA-256 pinned loader.
    const top=()=>active.module.HEAPU32[5313312/4];
    return {
      evaluate:packet=>active.instance(packet),
      top,capacity:()=>active.module.HEAPU8.byteLength,
      refresh(core,force=false) {
        if(!force && top()<24*1024*1024) return false;
        const old=active;
        active=make();
        if(!core.api.reconnect()) {active=old;throw Error('恢复 Giac 上下文失败');}
        return true;
      }
    };
  };
  global.createFirmware = async function(wasm, evaluate, monitor = () => {}) {
    let api;
    function memory() { return new Uint8Array(api.memory.buffer); }
    function string(ptr, len) {
      const bytes=memory();
      const end=len==null ? bytes.indexOf(0,ptr) : ptr+len;
      if(ptr<0 || end<ptr || end>bytes.length) throw Error('固件数据长度无效');
      return dec.decode(bytes.subarray(ptr,end));
    }
    const imports = {
      arc: {
        giac(ptr,len,out,max) {
          const packet=string(ptr,len);
          monitor(packet);
          const data=enc.encode(evaluate(packet));
          if(data.length>max) return -1;
          memory().set(data,out);
          return data.length;
        }
      },
      wasi_snapshot_preview1: {
        fd_close:()=>8, fd_seek:()=>8, fd_write:()=>8,
        random_get(ptr,len){
          global.crypto.getRandomValues(memory().subarray(ptr,ptr+len));
          return 0;
        }
      }
    };
    const result=await WebAssembly.instantiate(wasm,imports);
    api=result.instance.exports;
    api._initialize();
    const call=(fn,source='',...args)=>{
      const data=enc.encode(source);
      if(data.length>65536) throw Error('单次输入过长');
      memory().set(data,api.input());
      return string(api[fn](data.length,...args));
    };
    return {api,call,string,memory};
  };
})(globalThis);
