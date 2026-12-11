'use strict';
const $=s=>document.querySelector(s),cv=$('#lcd'),ctx=cv.getContext('2d',{alpha:false}),im=ctx.createImageData(240,240);
const names=['FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC','OCT−','OCT+'];
const hints=['DRY','','TOY','','','','STOP','','','LOOP','PLAY','RESTART','PREV','NEXT'];
const roles=['SELECT','ALGORITHM','PRESETS','DRIVE','TONE','NOISE','ROOM','MASTER'];
let E,dv,P,B,C,ac,node,on=false,ms=0,samples=0,lastLCD=-1,loading=false;
const controls=[],buttons=[],keys=[];
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const u32=o=>dv.getUint32(P+o,true),set32=(o,v)=>dv.setUint32(P+o,v>>>0,true);
function command(i){if(on)set32(12,u32(12)|(1<<dv.getUint8(P+115352+i)))}
function key(i){if(on)set32(8,u32(8)|(1<<i))}
function knob(role,parent){
 const el=document.createElement('div');el.className='ctl';const label=document.createElement('div');label.textContent=roles[role];const dial=document.createElement('button');dial.className='dial';dial.setAttribute('role','slider');dial.setAttribute('aria-label',roles[role]);dial.setAttribute('aria-valuemin','0');dial.setAttribute('aria-valuemax',role===7?'1023':role<3?'38':'100');const out=document.createElement('output');out.textContent='—';el.append(label,dial,out);parent.append(el);controls[role]={dial,out};
 function turn(n){if(!on||!n)return;if(role===7)dv.setInt32(P+44,clamp(dv.getInt32(P+44,true)+n*20,0,1023),true);else{const ix=dv.getUint8(P+115366+role),p=P+16+4*ix;dv.setInt32(p,clamp(dv.getInt32(p,true)+n,-1000,1000),true)}}
 dial.addEventListener('wheel',e=>{e.preventDefault();turn(e.deltaY<0?1:-1)},{passive:false});
 dial.addEventListener('keydown',e=>{if(['ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(e.key)){e.preventDefault();turn(['ArrowUp','ArrowRight'].includes(e.key)?1:-1)}});
 let last=null;dial.addEventListener('pointerdown',e=>{last=e.clientY;dial.setPointerCapture(e.pointerId)});dial.addEventListener('pointermove',e=>{if(last===null)return;const n=Math.trunc((last-e.clientY)/5);if(n){turn(n);last-=n*5}});dial.addEventListener('lostpointercapture',()=>last=null);
}
[7,0,2,1].forEach(i=>knob(i,$('#left')));[3,4,5,6].forEach(i=>knob(i,$('#right')));
names.forEach((n,i)=>{const b=document.createElement('button');b.className='btn';b.textContent=n+(hints[i]?' / '+hints[i]:'');b.onclick=()=>command(i);$('#buttons').append(b);buttons.push(b)});
let white=0;for(let i=0;i<27;i++){const black=[1,3,5,8,10].includes(i%12),b=document.createElement('button'),s=document.createElement('span');b.className='key '+(black?'black':'white');s.textContent=String(i+1).padStart(2,'0');b.append(s);b.setAttribute('aria-label','Track '+(i+1));if(black)b.style.left=(100*white/16)+'%';else white++;b.onpointerdown=e=>{e.preventDefault();key(i)};b.onkeydown=e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();key(i)}};$('#keys').append(b);keys.push(b)}
function clear(){ctx.fillStyle='#101313';ctx.fillRect(0,0,240,240)}
function draw(){
 if(!E||!on){clear();return}
 const writes=u32(115348);if(writes!==lastLCD){lastLCD=writes;const raw=new Uint8Array(E.memory.buffer,P+148,115200);for(let i=0,j=0;i<raw.length;i+=2,j+=4){const c=(raw[i]<<8)|raw[i+1];im.data[j]=((c>>11)&31)*255/31;im.data[j+1]=((c>>5)&63)*255/63;im.data[j+2]=(c&31)*255/31;im.data[j+3]=255}ctx.putImageData(im,0,0)}
 for(let i=0;i<8;i++){let v,hi;if(i===7){v=dv.getInt32(P+44,true);hi=1023}else{E.rfm1_sim1_ctl(i,C);v=dv.getInt32(C,true);hi=dv.getInt32(C+8,true)}const c=controls[i];c.out.textContent=String(i===7?Math.round(v*100/1023):i<3?v+1:v).padStart(2,'0');c.dial.style.setProperty('--angle',(v*270/Math.max(1,hi)-135)+'deg');c.dial.setAttribute('aria-valuenow',v)}
 const km=dv.getUint32(E.rfm1_get(6)+104,true),raw=new Uint8Array(E.memory.buffer),pos={};for(let r=1;r<=4;r++)for(let c=0;c<11;c++){const id=dv.getInt8(km+r*11+c);if(id>=0)pos[id]=c*4+r-1}
 buttons.forEach((b,i)=>b.classList.toggle('on',!!raw[P+102+pos[raw[P+115352+i]]]));keys.forEach((b,i)=>b.classList.toggle('on',!!raw[P+102+pos[14+i]]));
}
function render(event){const out=event.outputBuffer.getChannelData(0);if(!on){out.fill(0);return}for(let off=0;off<out.length;){const n=Math.min(128,out.length-off),due=Math.floor(samples*1000/44100);while(ms<=due){E.rfm1_tick(ms);if(ms%15===0)E.rfm1_frame();else E.rfm1_idle();ms++}E.rfm1_audio(B,n);const a=new Int16Array(E.memory.buffer,B,n*2);for(let j=0;j<n;j++)out[off+j]=a[j*2]/32768;off+=n;samples+=n}}
function fail(e){$('#error').textContent=String(e.message||e);$('#status').textContent='ERROR'}
async function stop(){on=false;if(ac)await ac.suspend();if(E)E.rfm1_shutdown();$('#power').textContent='Power on';buttons.concat(keys).forEach(b=>b.classList.remove('on'));clear()}
$('#firmware').onchange=async e=>{
 if(loading)return;loading=true;$('#power').disabled=true;$('#error').textContent='';
 try{await stop();E=null;const f=e.target.files[0];if(!f)return;if(f.size>4*1024*1024)throw Error('File too large');const mod=await WebAssembly.compile(await f.arrayBuffer());const sections=WebAssembly.Module.customSections(mod,'rfm1');if(sections.length!==1)throw Error('Not a supported RFM1 file');const manifest=JSON.parse(new TextDecoder().decode(sections[0]));if(manifest.id!=='lotus39'||manifest.abi!==6)throw Error('Select a trusted LOTUS39 ABI 6 file');const instance=await WebAssembly.instantiate(mod,{}),x=instance.exports;
 for(const n of ['rfm1_get','rfm1_layout','rfm1_alloc','rfm1_audio','rfm1_init','rfm1_tick','rfm1_frame','rfm1_idle','rfm1_options','rfm1_boot_options','rfm1_sim1_ctl','rfm1_flash_stage','rfm1_shutdown'])if(typeof x[n]!=='function')throw Error('Missing '+n);
 const expected={0:115384,3:8,4:12,5:16,6:44,9:102,11:148,12:115348,13:115352,14:115366,30:100,31:104};for(const [i,v] of Object.entries(expected)){if(Number(i)===0)continue;if(x.rfm1_layout(Number(i))!==v)throw Error('Incompatible panel layout '+i)}
 E=x;dv=new DataView(E.memory.buffer);const core=E.rfm1_get(6);if(!core)throw Error('Invalid descriptor');P=dv.getUint32(core+100,true);B=E.rfm1_alloc(512);C=E.rfm1_alloc(76);if(!P||!B||!C||P+115384>dv.byteLength||B+512>dv.byteLength||C+76>dv.byteLength)throw Error('Invalid buffer');
 $('#power').disabled=false;$('#status').textContent='READY · '+f.name;
 }catch(err){E=null;fail(err)}finally{loading=false}
};
$('#power').onclick=async()=>{try{if(!E)return;if(on){await stop();$('#status').textContent='POWER OFF';return}if(!ac){ac=new (window.AudioContext||window.webkitAudioContext)({sampleRate:44100});if(ac.sampleRate!==44100)throw Error('44.1 kHz AudioContext is required');node=ac.createScriptProcessor(512,0,1);node.onaudioprocess=render;node.connect(ac.destination)}E.rfm1_flash_stage(0,0);E.rfm1_options(0,0,0,1);E.rfm1_boot_options(-1,0,-1);E.rfm1_init(0);ms=samples=0;lastLCD=-1;on=true;await ac.resume();$('#power').textContent='Power off';$('#status').textContent='RUNNING · 44.1 kHz';draw()}catch(err){on=false;fail(err)}};
document.addEventListener('keydown',e=>{if(!on||e.repeat||e.target.matches('button,input,textarea,a'))return;if(e.key==='ArrowRight'){command(13);e.preventDefault()}if(e.key==='ArrowLeft'){command(12);e.preventDefault()}if(e.key===' '){command(10);e.preventDefault()}});
clear();let last=0;requestAnimationFrame(function frame(t){if(t-last>75){draw();last=t}requestAnimationFrame(frame)});
