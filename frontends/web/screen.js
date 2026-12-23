const families=[
  'system-ui,"Microsoft YaHei","PingFang SC",sans-serif',
  'system-ui,"Microsoft YaHei","PingFang SC",sans-serif',
  '"Cambria Math","STIX Two Text","Times New Roman",serif',
  '"Cambria Math","Times New Roman",serif'
];
function paint(canvas,view) {
  const w=view.width,h=view.height;
  const ratio=view.lowPower?1:Math.min(Math.max(2,Math.min(devicePixelRatio||1,2.5)),Math.sqrt(8000000/(w*h)));
  const width=Math.max(w,Math.round(canvas.clientWidth*ratio)),height=Math.max(h,Math.round(canvas.clientHeight*ratio));
  if(canvas.width!==width || canvas.height!==height){canvas.width=width;canvas.height=height;}
  const c=canvas.getContext('2d',{alpha:false});
  c.setTransform(width/w,0,0,height/h,0,0);
  c.textBaseline='middle';c.lineCap='round';c.lineJoin='round';
  for(const [kind,x,y,a,b,rgb,k,font,s] of view.commands) {
    const color='#'+rgb.toString(16).padStart(6,'0');
    if(kind===0) {
      c.fillStyle=color;
      if(!k) c.fillRect(x,y,a,b);
      else {
        c.beginPath();
        if(c.roundRect)c.roundRect(x,y,a,b,k);
        else c.rect(x,y,a,b);
        c.fill();
      }
    } else if(kind===1) {
      const scale=font||1;
      c.lineWidth=k;c.strokeStyle=color;c.beginPath();c.moveTo(x/scale,y/scale);c.lineTo(a/scale,b/scale);c.stroke();
    } else if(kind===2) {
      c.fillStyle=color;
      const size=font>=2 ? b*1.08 : b;
      c.font=(font===3?'italic ':'')+(font===1?'600 ':'400 ')+size+'px '+families[font];
      const measured=c.measureText(s).width;
      c.fillText(s,x+Math.max(0,(a-measured)/2),y+(font>=2?0.8:0),Math.max(1,a+0.5));
    } else if(kind===3) {
      c.save();c.beginPath();c.rect(x,y,a,b);c.clip();
    } else if(kind===4) c.restore();
  }
}
function mount(ui) {
  const canvas=document.getElementById('lcd'),overlay=document.getElementById('touch');
  const display=document.getElementById('display'),ime=document.getElementById('ime');
  let contact=null,lastTarget='',timer;
  const position=e=>{
    const bounds=overlay.getBoundingClientRect();
    return [Math.round((e.clientX-bounds.left)*ui.state.width/bounds.width),Math.round((e.clientY-bounds.top)*ui.state.height/bounds.height)];
  };
  const action=(x,y)=>ui.state.targets.findLast(t=>x>=t[0] && x<t[0]+t[2] && y>=t[1] && y<t[1]+t[3])?.[4]||'';
  function tap(x,y,kind=0) {ui.queue('@tap',kind,x,y);}
  function focusField(){
    if(ui.state.ime && ui.state.editing && matchMedia('(pointer:coarse)').matches) {
      ime.focus({preventScroll:true});
    }
  }
  overlay.addEventListener('pointerdown',e=>{
    if(!ui.state || e.button!==0) return;
    const [x,y]=position(e);
    contact={x,y,key:action(x,y),moved:false,id:e.pointerId,scrollY:y};
    overlay.setPointerCapture(e.pointerId);
    e.preventDefault();
  });
  overlay.addEventListener('pointermove',e=>{
    if(!ui.state) return;
    const [x,y]=position(e);
    const key=action(x,y);
    if(key.startsWith('tplpick:') && (contact||e.pointerType==='mouse') && key!==lastTarget){
      tap(x,y,3);lastTarget=key;
    }
    if(!contact || contact.id!==e.pointerId) return;
    let c=contact;
    if(Math.abs(x-c.x)+Math.abs(y-c.y)>5) c.moved=true;
    if(c.moved && c.key==='tapeRail') {
      if(Math.abs(y-c.scrollY)>=2) {
        tap(c.x,y,4);
        c.scrollY=y;
      }
    } else if(c.moved && c.key==='caret') {
      if(!c.selecting) {tap(c.x,c.y);c.selecting=true;}
      tap(x,y,1);
    }
  });
  let last=0;
  overlay.addEventListener('pointerup',e=>{
    if(!contact || e.pointerId!==contact.id) return;
    const [x,y]=position(e),c=contact;contact=null;
    if(c.key==='caret' && !c.moved) {
      focusField();
      const now=performance.now();
      tap(x,y,now-last<300?2:0);last=now;
    } else if(c.key==='tapeRail' && c.moved) {
      // A rail drag has already been dispatched during pointermove.
    } else if(c.key==='smallWindow' && !c.moved) {
      ui.smallWindow();
    } else if(c.key.startsWith('tplpick:') || !c.moved) {
      ime.blur();tap(x,y);
    } else if(c.key==='point' && ui.state.tracing) tap(x,y);
    else if(!c.selecting) ui.queue('@drag',0,x-c.x,y-c.y,c.x,c.y);
  });
  overlay.addEventListener('pointercancel',()=>{contact=null;});
  overlay.addEventListener('click',e=>{
    if(e.detail!==0) return;
    const b=e.target.closest('button');
    if(!b) return;
    if(b.dataset.action==='caret') focusField();
    else ui.press(b.dataset.action);
  });
  display.addEventListener('wheel',e=>{
    if(!ui.state)return;
    e.preventDefault();
    if(ui.state.page==='plot') ui.press(e.deltaY<0?'zoomIn':'zoomOut');
    else if(['cas','constantGroups','constants'].includes(ui.state.page)) {
      const [x,y]=position(e);
      const horizontal=e.shiftKey||Math.abs(e.deltaX)>Math.abs(e.deltaY);
      // Wheel-up visits earlier records; dragging the tape down does the same.
      const dx=horizontal?-Math.sign(e.deltaX||e.deltaY)*72:0;
      const dy=horizontal?0:-Math.sign(e.deltaY)*24;
      ui.queue('@drag',0,dx,dy,x,y);
    } else ui.press(e.deltaY<0?'up':'down');
  },{passive:false});
  function input(e) {
    if(e.isComposing) return;
    const chars=ime.value;ime.value='';
    if(e.inputType==='deleteContentBackward') ui.press('delete');
    else if(e.inputType==='insertLineBreak') ui.press('exec');
    else if(chars) ui.press(chars.length===1?'txt:'+chars:'paste:'+chars,{physical:true});
  }
  ime.addEventListener('input',input);
  ime.addEventListener('compositionend',()=>queueMicrotask(()=>{if(ime.value)input({});}));
  ui.draw=view=>{
    ui.device.toggleAttribute('data-lite',view.lowPower);
    paint(canvas,view);
    const signature=JSON.stringify(view.targets);
    if(signature!==overlay.dataset.signature) {
      const nodes=view.targets.map(([x,y,w,h,key,label,state])=>{
        const node=document.createElement('button');
        node.type='button';node.dataset.action=key;node.setAttribute('aria-label',label);
        if(state&1) node.setAttribute('aria-current','true');
        if(view.page==='choices' && key.startsWith('pick:')) node.setAttribute('aria-pressed',String(!!(state&2)));
        if(key==='smallWindow') node.title='在独立小窗继续计算';
        Object.assign(node.style,{left:x*100/view.width+'%',top:y*100/view.height+'%',
          width:w*100/view.width+'%',height:h*100/view.height+'%'});
        return node;
      });
      overlay.replaceChildren(...nodes);
      overlay.dataset.signature=signature;
    }
    if(!view.editing || !view.ime) ime.blur();
    const status=document.getElementById('readout');
    const value=view.notice || view.draft || view.last || '';
    if(status.textContent!==value) status.textContent=value;
    clearTimeout(timer);
    if(view.notice) timer=setTimeout(()=>ui.press('dismiss'),view.warning?4800:2400);
    if(view.page!=='templates')lastTarget='';
  };
  ui.measure=()=>{
    const r=display.getBoundingClientRect();
    // One firmware unit is one CSS pixel. Higher pixel density only changes
    // raster resolution, never type size, line height or the number of rows.
    return {width:Math.round(r.width),height:Math.round(r.height)};
  };
  const observer=new ResizeObserver(()=>ui.queue(''));
  observer.observe(display);
}
export const screen={id:'screen',api:1,setup(r){r.add('mount','screen',mount);}};
