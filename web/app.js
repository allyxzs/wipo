import {EMPTY,togglePixel} from '/model.mjs';
const $ = id => document.getElementById(id);
let pixels=EMPTY,painting=false,brush='1';
const heart=['00000000','01100110','11111111','11111111','01111110','00111100','00011000','00000000'].join('');
const spark=['00011000','00011000','00111100','11111111','11111111','00111100','00011000','00011000'].join('');
function toast(message,error=false){const el=$('toast');el.textContent=message;el.className=error?'show bad':'show';clearTimeout(toast.timer);toast.timer=setTimeout(()=>el.className='',3300);}
function draw(){for(let i=0;i<64;i++){const cell=$('grid').children[i];cell.classList.toggle('on',pixels[i]==='1');cell.setAttribute('aria-pressed',pixels[i]==='1'?'true':'false');$('hero-matrix').children[i].classList.toggle('on',pixels[i]==='1');}}
function setPixel(i){if(!painting)return;const row=Math.floor(i/8),col=i%8;if(pixels[i]!==brush){pixels=togglePixel(pixels,row,col);draw();}}
for(let i=0;i<64;i++){
  const cell=document.createElement('button');cell.type='button';cell.className='pixel';cell.setAttribute('aria-label',`Linha ${Math.floor(i/8)+1}, coluna ${i%8+1}`);cell.setAttribute('aria-pressed','false');
  cell.addEventListener('pointerdown',e=>{painting=true;brush=pixels[i]==='1'?'0':'1';cell.setPointerCapture(e.pointerId);setPixel(i);});
  cell.addEventListener('pointerenter',e=>{if(e.buttons)setPixel(i);});
  cell.addEventListener('click',e=>{if(e.detail===0){pixels=togglePixel(pixels,Math.floor(i/8),i%8);draw();}});
  $('grid').append(cell);const preview=document.createElement('div');preview.className='dot';$('hero-matrix').append(preview);
}
document.addEventListener('pointerup',()=>painting=false);pixels=heart;draw();
// Pointer capture is kept on the grid so swipes across cells work on touch screens.
$('grid').addEventListener('pointermove',e=>{if(!painting)return;const target=document.elementFromPoint(e.clientX,e.clientY);if(target?.classList.contains('pixel'))setPixel([...$('grid').children].indexOf(target));});
$('clear').onclick=()=>{pixels=EMPTY;draw();};$('heart').onclick=()=>{pixels=heart;draw();};$('spark').onclick=()=>{pixels=spark;draw();};
$('message').oninput=()=>{$('count').textContent=`${$('message').value.length} / 120`;};$('message').dispatchEvent(new Event('input'));
async function post(path,data){try{const response=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});const result=await response.json();if(!response.ok)throw Error(result.error||`HTTP ${response.status}`);toast('Enviado para o display ✦');await refresh();}catch(e){toast(e.message||'Falha na conexão.',true);}}
$('send-text').onclick=()=>post('/api/message',{text:$('message').value});$('send-pixels').onclick=()=>post('/api/pixels',{pixels});
async function refresh(){try{const res=await fetch('/api/state',{cache:'no-store'});if(!res.ok)throw Error();const state=await res.json();$('status').textContent=state.mode==='demo'?'Modo demonstração':state.online?'Conectado':'Modo ponto de acesso';$('connection').textContent=state.mode==='demo'?'Simulador local':state.online?'ESP32 conectado':'ESP32 em modo AP';$('device-kind').textContent=state.display==='lcd'?'LCD 16 × 2':'MATRIZ 8 × 8';$('send-pixels').disabled=state.display==='lcd';$('send-pixels').textContent=state.display==='lcd'?'Pixel art requer matriz 8 × 8':'Exibir no display →';$('screen-text').textContent=state.kind==='pixels'?'✦ PIXEL ART':state.text||'PRONTO PARA CRIAR';document.body.classList.toggle('offline',false);}catch{$('status').textContent='Sem conexão';$('connection').textContent='Dispositivo indisponível';document.body.classList.add('offline');}}
refresh();setInterval(refresh,5000);
