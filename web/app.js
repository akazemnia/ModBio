import {DemoReactor} from './simulator.js';
import {MotorLink} from './serial.js';
import {volumeMl,csv} from './protocol.js';
const $=id=>document.getElementById(id);
let demo=new DemoReactor(), mode='demo', capacity=0, running=false, started=0, elapsed=0, sessionId='', rows=[], history=[], telemetry=null, selected=false, connecting=false, sending=false;
const events=[];
function note(text) { $('message').textContent=text;events.push(`${new Date().toLocaleTimeString()}  ${text}`);if(events.length>60)events.shift();$('terminal').textContent=events.join('\n'); }
function fail(error) { note(error.message||String(error)); }
const link=new MotorLink(state=>{
  $('connection').textContent=state;
  if(!link.ready && mode==='live') {running=false;telemetry=null;}
  render();
},status=>{
  telemetry={...status,at:Date.now()};
  if(mode==='live' && running && link.ready) record();
  render();
},note);
function fresh() {return mode==='demo'||(link.ready&&telemetry&&Date.now()-telemetry.at<2500);}
function seconds(){return running?(Date.now()-started)/1000:elapsed;}
function record() {
  if(rows.length>=10000){stopExperiment();note('10,000-sample limit reached. Download your data, then reset.');return;}
  const live=mode==='live';
  if(live&&!fresh())return;
  const row={timestamp:new Date().toISOString(),experiment_id:sessionId,reactor_capacity_ml:capacity,source:live?'ARDUINO_ENCODER':'SIMULATED',temperature_c:live?null:Number(demo.temperature.toFixed(3)),target_c:live?null:demo.target,motor_pwm:live?telemetry.pwm:Math.round(demo.power*255/100),encoder_counts:live?telemetry.counts:null,rpm:live?telemetry.rpm:Math.round(demo.rpm),rpm_calibrated:live?telemetry.calibrated:false,thermal_output:live?'NOT_CONNECTED':demo.output};
  rows.push(row);history.push({...row,t:seconds()});if(history.length>300)history.shift();
}
function chart(id,key,target=false){
  const svg=$(id),points=history.filter(p=>Number.isFinite(p[key]));
  let min=0,max=100;
  if(points.length){const values=points.map(p=>p[key]);if(target)values.push(demo.target);min=Math.min(...values);max=Math.max(...values);const pad=Math.max((max-min)*.15,key==='rpm'?10:1);min-=pad;max+=pad;}
  const x0=points.length?points[0].t:0,x1=Math.max(x0+10,points.at(-1)?.t??60);
  const x=t=>45+(t-x0)/(x1-x0)*420,y=v=>185-(v-min)/(max-min)*165;
  let content='';
  for(let i=0;i<=4;i++){const v=min+(max-min)*i/4,yy=y(v);content+=`<line x1="45" x2="465" y1="${yy}" y2="${yy}" stroke="#e3e7eb"/><text x="38" y="${yy+3}" text-anchor="end">${v.toFixed(key==='rpm'?0:1)}</text>`;}
  content+='<text x="250" y="216" text-anchor="middle">Elapsed time (seconds)</text>';
  content+=`<text x="45" y="201">${x0.toFixed(0)}</text><text x="465" y="201" text-anchor="end">${x1.toFixed(0)}</text>`;
  if(points.length){content+=`<polyline fill="none" stroke="#2879dd" stroke-width="1.7" points="${points.map(p=>`${x(p.t)},${y(p[key])}`).join(' ')}"/>`;if(target)content+=`<line x1="45" x2="465" y1="${y(demo.target)}" y2="${y(demo.target)}" stroke="#ef8a31" stroke-dasharray="5 4"/>`;}
  else content+=`<text x="250" y="100" text-anchor="middle">${mode==='live'&&key==='temperature_c'?'Temperature probe not connected':'Start an experiment to record readings'}</text>`;
  svg.innerHTML=content;
}
function render(){
  if(!selected)return;
  const live=mode==='live',valid=fresh();
  $('start').disabled=running||rows.length>=10000||(live&&!valid);
  $('stop').disabled=!running;$('reset').disabled=running;
  $('new-session').disabled=running||connecting||sending;
  $('experiment-state').textContent=running?'Running · recording':'Stopped';$('experiment-state').classList.toggle('running',running);
  $('elapsed').textContent=`${Math.floor(seconds()/60).toString().padStart(2,'0')}:${Math.floor(seconds()%60).toString().padStart(2,'0')}`;
  $('samples').textContent=rows.length;$('download').disabled=!rows.length;
  $('motor-set').disabled=!running||!valid||sending;
  $('motor-stop').disabled=live&&!link.ready;
  $('connect').hidden=!live||link.ready;$('connect').disabled=connecting||link.busy||!!link.port;
  $('disconnect').hidden=!live||!link.ready;
  $('pwm').textContent=live?(valid?`${telemetry.pwm} / 255`:'—'): `${Math.round(demo.power*255/100)} / 255`;
  $('rpm').textContent=live?(valid&&telemetry.rpm!==null?telemetry.rpm.toFixed(1):'—'):Math.round(demo.rpm);
  $('counts').textContent=live&&valid?telemetry.counts:'—';
  $('rpm-note').textContent=live?(valid?(telemetry.calibrated?'Encoder reading · signed direction':'Encoder reading · RPM calibration not verified'):'Waiting for Arduino readings'):'Simulated RPM · not a calibrated motor model';
  $('temperature').textContent=live?'— °C':demo.temperature.toFixed(2)+' °C';
  $('target').disabled=live;$('target-set').disabled=live;
  for(const b of document.querySelectorAll('[data-mode]')){b.disabled=live||!running;b.setAttribute('aria-pressed',String(!live&&demo.mode===b.dataset.mode));b.classList.toggle('selected',!live&&demo.mode===b.dataset.mode);}
  $('thermal-state').textContent=live?'Output: not connected':`Output: ${demo.output}`;
  chart('temperature-chart','temperature_c',!live);chart('rpm-chart','rpm');
}
async function stopOutputs(){demo.stopAll();if(link.port)await link.stop();$('power').value=0;render();}
async function stopExperiment(){elapsed=seconds();running=false;render();try{await stopOutputs();note(mode==='live'?'Stop sent. Check reported PWM reaches 0.':'Experiment stopped. Demo outputs are off.');}catch(e){await link.disconnect();fail(e);}}
$('setup-form').addEventListener('change',()=>{$('custom-size').hidden=new FormData($('setup-form')).get('size')!=='custom';$('capacity').required=!$('custom-size').hidden;});
$('setup-form').addEventListener('submit',e=>{
  e.preventDefault();try{
    const data=new FormData(e.target);capacity=volumeMl(data.get('size'),$('capacity').value,$('unit').value);mode=data.get('mode');
    demo=new DemoReactor();telemetry=null;running=false;elapsed=0;history=[];selected=true;sessionId='';
    $('setup').hidden=true;$('dashboard').hidden=false;$('power').value=0;$('target').value=25;
    const label=capacity>=1000?`${capacity/1000} L`:`${capacity} mL`;
    $('profile').textContent=`M0 · ${label} vessel · ${mode==='live'?'Arduino mixing':'Demo practice'}`;$('size-label').textContent=label;
    $('banner').classList.toggle('live',mode==='live');
    $('banner').textContent=mode==='live'?'ARDUINO MODE · Mixing and encoder only. Temperature, pH, dissolved oxygen, laser and pumps are not connected.':'DEMO MODE · All active readings are simulated. No equipment is controlled.';
    $('connection').textContent=mode==='live'?'Disconnected · readings unavailable':'Demo · no equipment connected';
    $('serial-help').textContent=mode==='live'?'Use desktop Chrome or Edge. Upload ModBioMotor first; close Arduino Serial Monitor.':'';
    $('temperature-note').textContent=mode==='live'?'No temperature probe connected':'Simulated liquid temperature';
    $('thermal-note').textContent=mode==='live'?'Heating and cooling hardware is not enabled.':'Demo only · target range 10–40 °C';
    $('temp-legend').textContent=mode==='live'?'No temperature measurements':'Blue: simulated temperature · Orange: target';
    $('rpm-legend').textContent=mode==='live'?'Encoder RPM · verify calibration before use':'Simulated readings';
    note('Reactor selected. Press Start to record, then Set & run to mix.');render();window.scrollTo(0,0);
  }catch(error){$('setup-error').textContent=error.message;}
});
$('connect').onclick=async()=>{connecting=true;render();try{await link.connect();note('Arduino connected. Motor is stopped. Press Start to begin recording.');}catch(e){fail(e);}finally{connecting=false;render();}};
$('disconnect').onclick=async()=>{elapsed=seconds();running=false;await link.disconnect();note('Connection closed. Reconnect explicitly to start again.');render();};
$('start').onclick=()=>{if(running||(mode==='live'&&!fresh()))return;sessionId=new Date().toISOString();started=Date.now();elapsed=0;history=[];running=true;note('Experiment started. Recording data; outputs remain off until you set them.');record();render();};
$('stop').onclick=stopExperiment;
$('stop-all').onclick=async()=>{await stopExperiment();};
$('motor-form').onsubmit=async e=>{e.preventDefault();if(!running||sending)return;sending=true;render();try{const value=Number($('power').value);if(mode==='live')await link.setPower(value);else demo.setPower(value);note(mode==='live'?'Motor command sent. Reported PWM confirms the applied setting.':`Demo motor power set to ${value}%.`);}catch(error){fail(error);if(mode==='live')await link.disconnect();}finally{sending=false;render();}};
$('motor-stop').onclick=async()=>{try{if(mode==='live')await link.stop();else demo.setPower(0);$('power').value=0;note(mode==='live'?'Motor stop sent. Wait for reported PWM 0.':'Demo mixing stopped.');}catch(error){fail(error);await link.disconnect();}render();};
$('target-form').onsubmit=e=>{e.preventDefault();if(mode==='live')return;try{demo.setTarget(Number($('target').value));note('Demo temperature target updated.');}catch(error){fail(error);}render();};
for(const b of document.querySelectorAll('[data-mode]'))b.onclick=()=>{if(mode==='live'||!running)return;demo.setMode(b.dataset.mode);note(`Demo thermal mode: ${b.dataset.mode}.`);render();};
$('download').onclick=()=>{const url=URL.createObjectURL(new Blob([csv(rows)],{type:'text/csv;charset=utf-8'}));const a=document.createElement('a');a.href=url;a.download=`ModBio-experiments-${new Date().toISOString().replaceAll(':','-')}.csv`;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);note('CSV downloaded. Each row includes reactor size and its data source.');};
$('reset').onclick=()=>{if(running)return;if(rows.length&&!window.confirm('Reset clears recorded data from this tab. Download CSV first if you want to keep it. Clear the data?'))return;rows=[];history=[];elapsed=0;demo=new DemoReactor();$('power').value=0;$('target').value=25;note('Recorded data cleared. Reactor selection retained.');render();};
$('new-session').onclick=async()=>{if(running)return;await link.disconnect();demo.stopAll();selected=false;$('dashboard').hidden=true;$('setup').hidden=false;$('setup-error').textContent='';note('Existing recorded rows are retained for download.');};
$('clear-log').onclick=()=>{events.length=0;$('terminal').textContent='';};
window.addEventListener('beforeunload',e=>{if(rows.length||link.ready){e.preventDefault();e.returnValue='';}});
document.addEventListener('visibilitychange',async()=>{if(document.hidden&&mode==='live'&&link.ready){elapsed=seconds();running=false;await link.disconnect();note('Arduino disconnected because the page was hidden. Reconnect when ready.');}});
for(const name of ['P1 (IN)','P2 (OUT)','P3','P4']){const div=document.createElement('div');div.className='pump-row';div.innerHTML=`<b>${name}</b><span>Not connected</span><div><button disabled>Set</button> <button disabled>Switch</button><br><button disabled>Direction</button></div>`;$('pumps').append(div);}
setInterval(()=>{if(!selected)return;if(mode==='demo'){demo.step(1);if(running)record();}render();},1000);
