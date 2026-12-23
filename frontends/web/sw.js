const bucket='arc-lite-0.0.7-c5265b70cd21';
const files=['./','index.html','arc.svg','arc-192.png','arc-512.png','app.webmanifest','device.css','shell.css','app-layout.css',
  'app-layout.js','bridge.js','keypad.js','main.js','screen.js','templates.js','ui.js','worker.js',
  'firmware.wasm','giac/giac.js','giac/giac.wasm'];
self.addEventListener('install',e=>e.waitUntil((async()=>{
  const cache=await caches.open(bucket);
  await cache.addAll(files.map(url=>new Request(url,{cache:'reload'})));
  await self.skipWaiting();
})()));
self.addEventListener('activate',e=>e.waitUntil((async()=>{
  for(const key of await caches.keys()) if(key.startsWith('arc-lite-') && key!==bucket) await caches.delete(key);
  await self.clients.claim();
})()));
self.addEventListener('fetch',e=>{
  if(e.request.method!=='GET' || !e.request.url.startsWith(self.registration.scope)) return;
  e.respondWith((async()=>{
    const cache=await caches.open(bucket);
    return await cache.match(e.request,{ignoreSearch:true}) || fetch(e.request);
  })());
});
