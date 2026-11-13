// Web page of the performance lab (served from the board at http://<ip>/)
#pragma once

static const char PAGE_HTML[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Performance Lab</title>
<style>
:root{--bg:#f4f6f4;--card:#fff;--ink:#1c2a1f;--mute:#5d6b60;--line:#d5ddd6;--ok:#1e7a3c;--bad:#b3261e;--acc:#1f5fa8}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.4 system-ui,Segoe UI,Roboto,sans-serif}
header{background:#1e3a28;color:#fff;padding:10px 14px;display:flex;flex-wrap:wrap;gap:8px 16px;align-items:center}
header h1{font-size:17px;margin:0}
#chip{font-size:12.5px;opacity:.9}
main{max-width:820px;margin:0 auto;padding:12px}
.tabs{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:10px}
.tabs button{background:#fff;color:var(--ink);border:1px solid var(--line)}
.tabs button.on{background:var(--acc);color:#fff;border-color:var(--acc)}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px;margin-bottom:12px}
.card h2{margin:0 0 6px;font-size:15px}
.tab{display:none}.tab.on{display:block}
label{display:block;font-size:12.5px;color:var(--mute);margin:8px 0 2px}
input,select{width:100%;padding:9px;border:1px solid var(--line);border-radius:7px;font-size:15px;background:#fff}
.row{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:8px}
button{padding:10px 14px;border:0;border-radius:8px;background:var(--acc);color:#fff;font-size:15px;font-weight:600;cursor:pointer}
button.go{background:var(--ok)}
button.alt{background:#fff;color:var(--ink);border:1px solid var(--line)}
button.warn{background:#fff;color:var(--bad);border:1px solid var(--bad)}
button:disabled{opacity:.5}
.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}
.log{font:12.5px/1.45 ui-monospace,Consolas,monospace;background:#101a13;color:#c9f0d3;border-radius:8px;padding:8px;min-height:60px;max-height:200px;overflow:auto;white-space:pre-wrap;margin-top:8px}
.scroll{overflow-x:auto}
table{border-collapse:collapse;font-size:12px;margin-top:6px;min-width:100%}
td,th{border-bottom:1px solid var(--line);padding:3px 6px;text-align:left;white-space:nowrap}
small{color:var(--mute)}
.note{background:#fff7e0;border:1px solid #ecd58a;border-radius:8px;padding:8px;font-size:13px;margin-top:8px}
</style></head><body>
<header><h1>Performance Lab</h1><span id="chip">connecting...</span></header>
<main>
<div class="tabs">
 <button data-t="t1" class="on">1 Camera speed</button>
 <button data-t="t2">2 Picture delivery</button>
 <button data-t="t3">3 Live stream</button>
 <button data-t="t4">4 Stability / range</button>
 <button data-t="t5">Results</button>
</div>

<div id="t1" class="tab on card">
 <h2>1. Camera speed (measured inside the board, no Wi-Fi involved)</h2>
 <small>The board takes pictures one after another and times each one. This shows how fast the camera and JPEG hardware can go.</small>
 <div class="row">
  <div><label>Sizes to test</label>
   <select id="b1sizes"><option value="QVGA,VGA,SVGA">QVGA, VGA, SVGA</option><option value="QVGA,VGA,SVGA,XGA,UXGA">QVGA to UXGA (5 sizes)</option><option value="VGA">VGA only</option></select></div>
  <div><label>JPEG qualities</label>
   <select id="b1q"><option value="12">12 (rover setting)</option><option value="12,20">12 and 20</option><option value="8,12,20">8, 12 and 20</option></select></div>
  <div><label>Pictures per run</label><input id="b1n" type="number" value="100" min="20" max="300"></div>
  <div><label>Repeats</label><input id="b1r" type="number" value="3" min="1" max="10"></div>
 </div>
 <div class="note">Close any other page that shows live video first. Nothing else should use the camera during this test.</div>
 <div class="btns"><button id="b1go" class="go">Run camera speed test</button><button class="alt stop">Stop</button></div>
 <div class="log" id="l1"></div>
</div>

<div id="t2" class="tab card">
 <h2>2. Picture delivery over Wi-Fi (one picture at a time)</h2>
 <small>This page asks for a picture, waits until it has fully arrived, then asks again, for a fixed time. It measures how long one picture takes from request to arrival and how many pictures per second you get.</small>
 <div class="row">
  <div><label>Picture size</label><select id="b2f"><option>QVGA</option><option selected>VGA</option><option>SVGA</option><option>XGA</option></select></div>
  <div><label>JPEG quality</label><select id="b2q"><option>8</option><option selected>12</option><option>20</option></select></div>
  <div><label>Duration (s)</label><input id="b2t" type="number" value="30" min="5" max="300"></div>
  <div><label>Tag (e.g. distance 1m)</label><input id="b2tag" value="1m"></div>
 </div>
 <div class="btns"><button id="b2go" class="go">Run delivery test</button><button class="alt stop">Stop</button><button id="b2raw" class="alt">Download raw timings (last run)</button></div>
 <div class="log" id="l2"></div>
</div>

<div id="t3" class="tab card">
 <h2>3. Live stream rate</h2>
 <small>Opens the live video, counts the frames that arrive, and times the gaps between them. Shows the frame rate you really get when streaming.</small>
 <div class="row">
  <div><label>Picture size</label><select id="b3f"><option>QVGA</option><option selected>VGA</option><option>SVGA</option><option>XGA</option></select></div>
  <div><label>JPEG quality</label><select id="b3q"><option>8</option><option selected>12</option><option>20</option></select></div>
  <div><label>Duration (s)</label><input id="b3t" type="number" value="30" min="5" max="300"></div>
  <div><label>Tag</label><input id="b3tag" value="1m"></div>
 </div>
 <div class="btns"><button id="b3go" class="go">Run stream test</button><button class="alt stop">Stop</button></div>
 <div class="log" id="l3"></div>
</div>

<div id="t4" class="tab card">
 <h2>4. Stability and range log</h2>
 <small>Asks the board for its status once per second and records the signal strength (RSSI), the reply time, memory and reconnects. For a range test, change the Tag while it runs (for example when you walk to 5 m) and every row after that carries the new tag.</small>
 <div class="row">
  <div><label>Duration (minutes)</label><input id="b4t" type="number" value="5" min="1" max="120"></div>
  <div><label>Tag (change it any time)</label><input id="b4tag" value="1m"></div>
 </div>
 <div class="btns"><button id="b4go" class="go">Start logging</button><button class="alt stop">Stop</button><button id="b4raw" class="alt">Download raw log (last run)</button></div>
 <div class="log" id="l4"></div>
</div>

<div id="t5" class="tab card">
 <h2>Results table</h2>
 <small>Every finished test adds one row. Download it at the end of the session and also copy the raw files.</small>
 <div class="btns"><button id="rCsv">Download results_summary.csv</button><button id="rClear" class="warn">Clear table</button></div>
 <div class="scroll"><table id="rt"></table></div>
</div>
</main>
<script>
const $=id=>document.getElementById(id);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
let abort=false, running=false, lastRaw2='', lastRaw4='';
const RKEY='cam_perf_results_v1';
let results=[];try{results=JSON.parse(localStorage.getItem(RKEY)||'[]')}catch(e){}
const RCOLS=['test','tag','started_iso','frame','quality','width','height','duration_s','n','fails','fps','mean_ms','p50_ms','p95_ms','p99_ms','max_ms','mean_bytes','kB_per_s','rssi_mean','rssi_min','rssi_max','extra'];

document.querySelectorAll('.tabs button').forEach(b=>b.onclick=()=>{
  document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x===b));
  document.querySelectorAll('.tab').forEach(x=>x.classList.toggle('on',x.id===b.dataset.t));
  if(b.dataset.t==='t5')renderResults();
});
document.querySelectorAll('.stop').forEach(b=>b.onclick=()=>{abort=true});

function pct(a,p){if(!a.length)return NaN;const s=[...a].sort((x,y)=>x-y);return s[Math.floor(p*(s.length-1))]}
function mean(a){return a.length?a.reduce((x,y)=>x+y,0)/a.length:NaN}
function f(x,d=1){return (typeof x==='number'&&isFinite(x))?x.toFixed(d):''}
function logTo(id,t,clear){const l=$(id);if(clear)l.textContent='';l.textContent+=t+'\n';l.scrollTop=l.scrollHeight}
function csvCell(v){v=String(v==null?'':v);return /[",\n]/.test(v)?'"'+v.replace(/"/g,'""')+'"':v}
function download(name,text){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));a.download=name;document.body.appendChild(a);a.click();a.remove()}
function stamp(){return new Date().toISOString().slice(0,16).replace(/[:T]/g,'-')}
function addResult(o){results.push(o);try{localStorage.setItem(RKEY,JSON.stringify(results))}catch(e){}}
function renderResults(){
  $('rt').innerHTML='<tr>'+RCOLS.map(c=>'<th>'+c+'</th>').join('')+'</tr>'+results.map(r=>'<tr>'+RCOLS.map(c=>'<td>'+(r[c]==null?'':r[c])+'</td>').join('')+'</tr>').join('');
}
$('rCsv').onclick=()=>{if(!results.length)return;download('results_summary_'+stamp()+'.csv',[RCOLS.join(',')].concat(results.map(r=>RCOLS.map(c=>csvCell(r[c])).join(','))).join('\n')+'\n')};
$('rClear').onclick=()=>{if(results.length&&confirm('Clear the results table? Download it first!')){results=[];try{localStorage.setItem(RKEY,'[]')}catch(e){}renderResults()}};

async function getStatus(ms){
  const c=new AbortController();const t=setTimeout(()=>c.abort(),ms||3000);
  try{const r=await fetch('/status',{cache:'no-store',signal:c.signal});const j=await r.json();clearTimeout(t);return j}catch(e){clearTimeout(t);return null}
}
async function refreshChip(){const s=await getStatus();$('chip').textContent=s?(s.ssid+' | '+s.ip+' | '+s.rssi+' dBm | '+s.frame+' q'+s.quality):'board not reachable'}
async function ctl(v,val){const r=await fetch('/control?var='+v+'&val='+encodeURIComponent(val),{cache:'no-store'});if(!r.ok)throw new Error('could not set '+v+'='+val);return r.json()}
function lock(on){running=on;document.querySelectorAll('.go').forEach(b=>b.disabled=on)}

/* ---------- 1: on-board camera speed ---------- */
$('b1go').onclick=async()=>{
  if(running)return;lock(true);abort=false;logTo('l1','Starting...',true);
  const sizes=$('b1sizes').value.split(','),quals=$('b1q').value.split(','),n=parseInt($('b1n').value)||100,reps=parseInt($('b1r').value)||3;
  try{for(let rep=1;rep<=reps&&!abort;rep++)for(const s of sizes)for(const q of quals){
    if(abort)break;logTo('l1','run '+rep+': '+s+' q'+q+' ...');
    const r=await fetch('/bench?fs='+s+'&q='+q+'&n='+n,{cache:'no-store'});if(!r.ok)throw new Error('bench failed (size not available?)');
    const j=await r.json();
    logTo('l1','   '+j.fps.toFixed(1)+' fps, grab mean '+j.grab_mean_ms.toFixed(1)+' ms, p95 '+j.grab_p95_ms.toFixed(1)+' ms, '+(j.bytes_mean/1024).toFixed(1)+' KB per picture');
    addResult({test:'camera_speed_onboard',tag:'rep'+rep,started_iso:new Date().toISOString(),frame:j.frame,quality:j.quality,width:j.w,height:j.h,duration_s:j.total_s,n:j.ok,fails:j.n-j.ok,fps:f(j.fps,2),mean_ms:f(j.grab_mean_ms,2),p50_ms:f(j.grab_p50_ms,2),p95_ms:f(j.grab_p95_ms,2),p99_ms:'',max_ms:f(j.grab_max_ms,2),mean_bytes:Math.round(j.bytes_mean),kB_per_s:'',rssi_mean:'',rssi_min:'',rssi_max:'',extra:'bytes_min='+j.bytes_min+' bytes_max='+j.bytes_max});
  }
  try{await ctl('frame','VGA');await ctl('quality','12')}catch(e){}
  logTo('l1',abort?'Stopped.':'Finished. See the Results tab.')}
  catch(e){logTo('l1','ERROR: '+e.message)}
  lock(false);refreshChip();
};

/* ---------- 2: picture delivery ---------- */
$('b2go').onclick=async()=>{
  if(running)return;lock(true);abort=false;logTo('l2','Starting...',true);
  const fr=$('b2f').value,q=$('b2q').value,T=parseInt($('b2t').value)||30,tag=$('b2tag').value;
  try{
    await ctl('frame',fr);await ctl('quality',q);await sleep(500);
    const s0=await getStatus();const lat=[],bytes=[],raw=['index,t_start_ms,total_ms,bytes,ok'];let fails=0,i=0,w=0,h=0;
    const T0=performance.now();
    while(!abort&&performance.now()-T0<T*1000){
      const t1=performance.now();let ok=1,b=0;
      try{const r=await fetch('/capture?'+Date.now(),{cache:'no-store'});if(!r.ok)throw 0;const bl=await r.blob();b=bl.size;if(!w){w=r.headers.get('X-Frame-W');h=r.headers.get('X-Frame-H')}}
      catch(e){ok=0;fails++}
      const dt=performance.now()-t1;i++;
      if(ok){lat.push(dt);bytes.push(b)}
      raw.push([i,(t1-T0).toFixed(1),dt.toFixed(1),b,ok].join(','));
      if(i%20===0)logTo('l2',i+' pictures, last '+dt.toFixed(0)+' ms');
      if(!ok)await sleep(200);
    }
    const el=(performance.now()-T0)/1000;const s1=await getStatus();
    const rs=[s0&&s0.rssi,s1&&s1.rssi].filter(x=>typeof x==='number');
    const o={test:'picture_delivery',tag:tag,started_iso:new Date(Date.now()-el*1000).toISOString(),frame:fr,quality:q,width:w,height:h,duration_s:el.toFixed(1),n:lat.length,fails:fails,fps:f(lat.length/el,2),mean_ms:f(mean(lat)),p50_ms:f(pct(lat,.5)),p95_ms:f(pct(lat,.95)),p99_ms:f(pct(lat,.99)),max_ms:f(Math.max(...lat)),mean_bytes:Math.round(mean(bytes)),kB_per_s:f(bytes.reduce((x,y)=>x+y,0)/1024/el),rssi_mean:f(mean(rs)),rssi_min:rs.length?Math.min(...rs):'',rssi_max:rs.length?Math.max(...rs):'',extra:'rssi from before and after the run'};
    addResult(o);lastRaw2=raw.join('\n')+'\n';
    logTo('l2',(abort?'Stopped. ':'Done. ')+o.n+' pictures in '+o.duration_s+' s = '+o.fps+' per second; time per picture mean '+o.mean_ms+' ms, p95 '+o.p95_ms+' ms, max '+o.max_ms+' ms; failures '+o.fails)
  }catch(e){logTo('l2','ERROR: '+e.message)}
  lock(false);refreshChip();
};
$('b2raw').onclick=()=>{if(lastRaw2)download('delivery_raw_'+stamp()+'.csv',lastRaw2);else alert('Run the test first.')};

/* ---------- 3: live stream rate ---------- */
$('b3go').onclick=async()=>{
  if(running)return;lock(true);abort=false;logTo('l3','Starting...',true);
  const fr=$('b3f').value,q=$('b3q').value,T=parseInt($('b3t').value)||30,tag=$('b3tag').value;
  try{
    await ctl('frame',fr);await ctl('quality',q);await sleep(500);
    const s0=await getStatus();
    const ctrl=new AbortController();const times=[];let bytes=0,tail='';
    const t0=performance.now();
    const timer=setInterval(()=>{if(abort||performance.now()-t0>T*1000)ctrl.abort()},200);
    try{
      const r=await fetch('http://'+location.hostname+':81/stream?'+Date.now(),{signal:ctrl.signal,cache:'no-store'});
      const rd=r.body.getReader();const dec=new TextDecoder('latin1');
      while(true){const {value,done}=await rd.read();if(done)break;bytes+=value.length;
        const s=tail+dec.decode(value,{stream:true});let i=0;
        while((i=s.indexOf('--camframe',i))>=0){times.push(performance.now());i+=10}
        tail=s.slice(-9)}
    }catch(e){if(e.name!=='AbortError')throw e}
    clearInterval(timer);
    const el=(performance.now()-t0)/1000;const s1=await getStatus();
    const gaps=[];for(let i=1;i<times.length;i++)gaps.push(times[i]-times[i-1]);
    const stalls=gaps.filter(g=>g>500).length;
    const rs=[s0&&s0.rssi,s1&&s1.rssi].filter(x=>typeof x==='number');
    const first=times.length?(times[0]-t0):NaN;
    const o={test:'live_stream',tag:tag,started_iso:new Date(Date.now()-el*1000).toISOString(),frame:fr,quality:q,width:'',height:'',duration_s:el.toFixed(1),n:times.length,fails:'',fps:f(Math.max(0,times.length-1)/((times[times.length-1]-times[0])/1000),2),mean_ms:f(mean(gaps)),p50_ms:f(pct(gaps,.5)),p95_ms:f(pct(gaps,.95)),p99_ms:f(pct(gaps,.99)),max_ms:f(Math.max(...gaps)),mean_bytes:times.length?Math.round(bytes/times.length):'',kB_per_s:f(bytes/1024/el),rssi_mean:f(mean(rs)),rssi_min:rs.length?Math.min(...rs):'',rssi_max:rs.length?Math.max(...rs):'',extra:'first_frame_ms='+f(first,0)+' stalls_over_500ms='+stalls+' (ms columns = gap between frames)'};
    addResult(o);
    logTo('l3',(abort?'Stopped. ':'Done. ')+o.n+' frames, '+o.fps+' fps; gap between frames mean '+o.mean_ms+' ms, p95 '+o.p95_ms+' ms, max '+o.max_ms+' ms; first frame after '+f(first,0)+' ms; stalls over 0.5 s: '+stalls)
  }catch(e){logTo('l3','ERROR: '+e.message)}
  lock(false);refreshChip();
};

/* ---------- 4: stability / range log ---------- */
$('b4go').onclick=async()=>{
  if(running)return;lock(true);abort=false;logTo('l4','Logging... change the Tag when you move.',true);
  const T=(parseFloat($('b4t').value)||5)*60;
  const raw=['time_iso,elapsed_s,tag,ok,rtt_ms,rssi_dbm,heap_bytes,psram_bytes,reconnects,last_outage_ms,uptime_s'];
  const rtts=[],rssis=[];let fails=0,n=0,gapStart=null,longestGap=0,firstRec=null,lastRec=0;
  const T0=performance.now();let nextShow=0;
  try{
    while(!abort&&performance.now()-T0<T*1000){
      const t1=performance.now();const s=await getStatus(2500);const dt=performance.now()-t1;n++;
      const el=(t1-T0)/1000,tag=$('b4tag').value;
      if(s){if(firstRec===null)firstRec=s.reconnects;lastRec=s.reconnects;rtts.push(dt);rssis.push(s.rssi);if(gapStart!==null){longestGap=Math.max(longestGap,t1-gapStart);gapStart=null}
        raw.push([new Date().toISOString(),el.toFixed(1),csvCell(tag),1,dt.toFixed(1),s.rssi,s.heap,s.psram,s.reconnects,s.last_outage_ms,s.uptime_s].join(','))}
      else{fails++;if(gapStart===null)gapStart=t1;raw.push([new Date().toISOString(),el.toFixed(1),csvCell(tag),0,'','','','','','',''].join(','))}
      if(el>=nextShow){nextShow=el+10;logTo('l4',el.toFixed(0)+' s | tag '+tag+' | '+(s?('rssi '+s.rssi+' dBm, reply '+dt.toFixed(0)+' ms, heap '+Math.round(s.heap/1024)+' KB, reconnects '+s.reconnects):'NO REPLY'))}
      const wait=1000-(performance.now()-t1);if(wait>0)await sleep(wait);
    }
    if(gapStart!==null)longestGap=Math.max(longestGap,performance.now()-gapStart);
    const el=(performance.now()-T0)/1000;
    const o={test:'stability_log',tag:$('b4tag').value+' (last tag)',started_iso:new Date(Date.now()-el*1000).toISOString(),frame:'',quality:'',width:'',height:'',duration_s:el.toFixed(0),n:rtts.length,fails:fails,fps:'',mean_ms:f(mean(rtts)),p50_ms:f(pct(rtts,.5)),p95_ms:f(pct(rtts,.95)),p99_ms:f(pct(rtts,.99)),max_ms:f(Math.max(...rtts)),mean_bytes:'',kB_per_s:'',rssi_mean:f(mean(rssis)),rssi_min:rssis.length?Math.min(...rssis):'',rssi_max:rssis.length?Math.max(...rssis):'',extra:'board_reconnects='+(lastRec-(firstRec||0))+' longest_no_reply_s='+f(longestGap/1000,1)+' (ms columns = reply time of /status)'};
    addResult(o);lastRaw4=raw.join('\n')+'\n';
    logTo('l4',(abort?'Stopped. ':'Done. ')+n+' samples, '+fails+' without reply, signal '+o.rssi_min+' to '+o.rssi_max+' dBm (mean '+o.rssi_mean+'), reconnects '+(lastRec-(firstRec||0))+', longest silence '+f(longestGap/1000,1)+' s. Download the raw log.')
  }catch(e){logTo('l4','ERROR: '+e.message)}
  lock(false);refreshChip();
};
$('b4raw').onclick=()=>{if(lastRaw4)download('stability_raw_'+stamp()+'.csv',lastRaw4);else alert('Run the log first.')};

refreshChip();setInterval(()=>{if(!running)refreshChip()},5000);
</script></body></html>)HTML";
