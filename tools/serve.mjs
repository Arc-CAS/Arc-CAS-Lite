import http from 'node:http';
import {spawn} from 'node:child_process';
import {readFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
import {resolve,extname,sep} from 'node:path';

const root=fileURLToPath(new URL('../frontends/web/',import.meta.url));
const types={'.js':'text/javascript; charset=utf-8','.html':'text/html; charset=utf-8',
  '.css':'text/css; charset=utf-8','.wasm':'application/wasm','.svg':'image/svg+xml',
  '.png':'image/png','.webmanifest':'application/manifest+json','.txt':'text/plain; charset=utf-8'};
export function serve(port=8766) {
  const server=http.createServer(async(req,res)=>{
    try {
      const url=new URL(req.url,'http://localhost/');
      const path=resolve(root,'.'+decodeURIComponent(url.pathname==='/'?'/index.html':url.pathname));
      if(!path.startsWith(resolve(root)+sep) || !['GET','HEAD'].includes(req.method) || !types[extname(path)]) throw Error();
      const data=await readFile(path);
      res.writeHead(200,{'Content-Type':types[extname(path)],'Content-Length':data.length,'Cache-Control':'no-cache',
        'X-Content-Type-Options':'nosniff','Referrer-Policy':'no-referrer'});
      res.end(req.method==='HEAD'?null:data);
    } catch {res.writeHead(404);res.end('Not found');}
  });
  return new Promise((ok,fail)=>{
    server.once('error',fail);
    server.listen(port,'127.0.0.1',()=>ok(server));
  });
}
if(process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)){
  let server;
  try{server=await serve(Number(process.env.PORT)||8766);}
  catch(e){if(e.code!=='EADDRINUSE')throw e;server=await serve(0);}
  const url='http://127.0.0.1:'+server.address().port+'/';
  console.log('弧光 CAS Lite  '+url);
  if(process.argv.includes('--open')){
    const program=process.platform==='darwin'?'open':process.platform==='win32'?'explorer.exe':'xdg-open';
    const child=spawn(program,[url],{detached:true,windowsHide:true,stdio:'ignore'});
    child.on('error',()=>console.log('请在浏览器打开 '+url));
    child.unref();
  }
}
