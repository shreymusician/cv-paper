// Web page of the capture station (served from the board at http://<ip>/)
#pragma once

static const char PAGE_HTML[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Capture Station</title>
<style>
:root{--bg:#f4f6f4;--card:#fff;--ink:#1c2a1f;--mute:#5d6b60;--line:#d5ddd6;--ok:#1e7a3c;--bad:#b3261e;--acc:#1f5fa8}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.4 system-ui,Segoe UI,Roboto,sans-serif}
header{background:#1e3a28;color:#fff;padding:10px 14px;display:flex;flex-wrap:wrap;gap:8px 16px;align-items:center}
header h1{font-size:17px;margin:0}
#chip{font-size:12.5px;opacity:.9}
main{max-width:760px;margin:0 auto;padding:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px;margin-bottom:12px}
.card h2{margin:0 0 8px;font-size:15px}
img#live{width:100%;background:#000;border-radius:8px;display:block;min-height:120px}
label{display:block;font-size:12.5px;color:var(--mute);margin:8px 0 2px}
input,select,textarea{width:100%;padding:9px;border:1px solid var(--line);border-radius:7px;font-size:15px;background:#fff}
.row{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.radios{display:flex;gap:8px}
.radios label{flex:1;margin:0;border:2px solid var(--line);border-radius:8px;padding:10px;text-align:center;font-size:15px;color:var(--ink);cursor:pointer}
.radios input{display:none}
.radios input:checked+span{font-weight:700}
.radios label.h:has(input:checked){border-color:var(--ok);background:#e6f4ea}
.radios label.d:has(input:checked){border-color:var(--bad);background:#fdeceb}
button{padding:11px 14px;border:0;border-radius:8px;background:var(--acc);color:#fff;font-size:15px;font-weight:600;cursor:pointer}
button.big{width:100%;font-size:18px;padding:15px;background:var(--ok);margin-top:10px}
button.alt{background:#fff;color:var(--ink);border:1px solid var(--line)}
button.warn{background:#fff;color:var(--bad);border:1px solid var(--bad)}
button:disabled{opacity:.5}
.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
.counts{display:flex;gap:10px;font-size:15px}
.counts div{flex:1;text-align:center;border-radius:8px;padding:8px}
.cH{background:#e6f4ea}.cD{background:#fdeceb}.cT{background:#eaf0f8}
.counts b{font-size:24px;display:block}
#msg{min-height:20px;margin-top:6px;font-size:14px}
table{width:100%;border-collapse:collapse;font-size:12px;margin-top:6px}
td,th{border-bottom:1px solid var(--line);padding:3px 4px;text-align:left;white-space:nowrap}
.scroll{overflow-x:auto}
#thumb{max-width:100%;border-radius:8px;margin-top:8px;display:none}
small{color:var(--mute)}
</style></head><body>
<header><h1>Capture Station</h1><span id="chip">connecting...</span></header>
<main>

<div class="card">
  <h2>1. Live view</h2>
  <img id="live" alt="live view (press Start)">
  <div class="btns">
    <button id="bLive" class="alt">Start live view</button>
    <small>One viewer at a time. Stop it before running other tests.</small>
  </div>
</div>

<div class="card">
  <h2>2. Camera settings</h2>
  <div class="row">
    <div><label>Picture size</label>
      <select id="sFrame"><option>QVGA</option><option>CIF</option><option selected>VGA</option><option>SVGA</option><option>XGA</option><option>SXGA</option><option>UXGA</option></select></div>
    <div><label>JPEG quality (4 best ... 30 smaller)</label>
      <select id="sQual"><option>6</option><option>8</option><option>10</option><option selected>12</option><option>15</option><option>20</option><option>30</option></select></div>
  </div>
  <div class="row">
    <div><label>Brightness</label>
      <select id="sBright"><option>-2</option><option>-1</option><option selected>0</option><option>1</option><option>2</option></select></div>
    <div><label>White flash LED</label>
      <select id="sFlash"><option value="0" selected>Off</option><option value="1">On</option></select></div>
  </div>
  <small>The rover uses VGA and quality 12. Keep those for the main data set so the pictures match the rover's.</small>
</div>

<div class="card">
  <h2>3. Describe the plant</h2>
  <label>Is the plant healthy or diseased? (required)</label>
  <div class="radios">
    <label class="h"><input type="radio" name="label" value="healthy"><span>Healthy</span></label>
    <label class="d"><input type="radio" name="label" value="diseased"><span>Diseased</span></label>
  </div>
  <div class="row">
    <div><label>Crop (required)</label><input id="fCrop" list="crops" placeholder="e.g. tomato"></div>
    <div><label>Plant ID (required)</label><input id="fPlant" placeholder="e.g. P01"></div>
  </div>
  <datalist id="crops"><option>tomato</option><option>potato</option><option>pepper</option><option>corn</option><option>apple</option><option>grape</option><option>strawberry</option><option>other</option></datalist>
  <div class="row">
    <div><label>Disease name (only if known)</label><input id="fDis" placeholder="optional"></div>
    <div><label>How do you know the label?</label>
      <select id="fSrc"><option value="expert">Checked by an expert</option><option value="visible_symptoms" selected>Clearly visible symptoms</option><option value="known_infected">Plant known to be infected</option><option value="unsure">Not sure</option></select></div>
  </div>
  <div class="row3">
    <div><label>Distance (cm)</label>
      <select id="fDist"><option>20</option><option selected>30</option><option>40</option><option>60</option><option>100</option></select></div>
    <div><label>Light</label>
      <select id="fLight"><option value="sunlight">Sunlight</option><option value="shade">Shade</option><option value="cloudy" selected>Cloudy</option><option value="indoor">Indoor</option><option value="evening">Evening</option></select></div>
    <div><label>Camera is</label>
      <select id="fState"><option value="handheld">Hand-held</option><option value="rover_stopped">On rover, stopped</option><option value="rover_moving">On rover, moving</option></select></div>
  </div>
  <label>Notes (optional)</label><input id="fNotes" placeholder="e.g. lower leaf, spots on edge">

  <button id="bCap" class="big">Capture and save picture</button>
  <div class="btns">
    <div style="flex:1"><label>Burst: pictures</label><input id="bN" type="number" value="5" min="2" max="20"></div>
    <div style="flex:1"><label>every (seconds)</label><input id="bGap" type="number" value="1" min="0.3" step="0.1"></div>
    <div style="flex:1;align-self:end"><button id="bBurst" class="alt" style="width:100%">Capture burst</button></div>
  </div>
  <small>A burst takes several pictures of the SAME plant in a row. It is used to test the "scan" idea (a decision from several frames).</small>
  <div id="msg"></div>
  <img id="thumb" alt="last picture">
</div>

<div class="card">
  <h2>4. Progress</h2>
  <div class="counts">
    <div class="cH"><b id="nH">0</b>healthy</div>
    <div class="cD"><b id="nD">0</b>diseased</div>
    <div class="cT"><b id="nT">0</b>total</div>
  </div>
  <div class="btns">
    <button id="bCsv">Download manifest.csv</button>
    <button id="bUndo" class="alt">Remove last row</button>
    <button id="bClear" class="warn">Clear all rows</button>
  </div>
  <small>Pictures are downloaded by the browser into its Downloads folder. The manifest lists every picture with its label. Download the manifest at the END of every session.</small>
  <div class="scroll"><table id="tbl"></table></div>
</div>

</main>
<script>
const $=id=>document.getElementById(id);
const KEY='cam_manifest_v1', FKEY='cam_form_v1';
let rows=[]; let status={}; let live=false; let busy=false;
try{rows=JSON.parse(localStorage.getItem(KEY)||'[]')}catch(e){rows=[]}

function say(t,bad){const m=$('msg');m.textContent=t;m.style.color=bad?'var(--bad)':'var(--ok)'}
function saveRows(){try{localStorage.setItem(KEY,JSON.stringify(rows))}catch(e){}}
function saveForm(){try{localStorage.setItem(FKEY,JSON.stringify({crop:$('fCrop').value,plant:$('fPlant').value,dis:$('fDis').value,src:$('fSrc').value,dist:$('fDist').value,light:$('fLight').value,state:$('fState').value,label:(document.querySelector('input[name=label]:checked')||{}).value||''}))}catch(e){}}
function loadForm(){try{const f=JSON.parse(localStorage.getItem(FKEY)||'{}');if(f.crop)$('fCrop').value=f.crop;if(f.plant)$('fPlant').value=f.plant;if(f.dis)$('fDis').value=f.dis;
 if(f.src)$('fSrc').value=f.src;if(f.dist)$('fDist').value=f.dist;if(f.light)$('fLight').value=f.light;if(f.state)$('fState').value=f.state;
 if(f.label){const r=document.querySelector('input[name=label][value='+f.label+']');if(r)r.checked=true}}catch(e){}}

async function refreshStatus(){
  try{const r=await fetch('/status',{cache:'no-store'});status=await r.json();
    $('chip').textContent=status.ssid+' | '+status.ip+' | '+status.rssi+' dBm | '+status.frame+' q'+status.quality+(status.flash?' | flash ON':'');
  }catch(e){$('chip').textContent='board not reachable'}
}
async function ctl(v,val){
  try{const r=await fetch('/control?var='+v+'&val='+encodeURIComponent(val),{cache:'no-store'});
    if(!r.ok)throw 0;status=await r.json();refreshStatus()}catch(e){say('Could not change '+v,true)}
}
$('sFrame').onchange=e=>ctl('frame',e.target.value);
$('sQual').onchange=e=>ctl('quality',e.target.value);
$('sBright').onchange=e=>ctl('brightness',e.target.value);
$('sFlash').onchange=e=>ctl('flash',e.target.value);

$('bLive').onclick=()=>{
  live=!live;const im=$('live');
  if(live){im.src='http://'+location.hostname+':81/stream?'+Date.now();$('bLive').textContent='Stop live view'}
  else{im.removeAttribute('src');$('bLive').textContent='Start live view'}
};

function pad(n,w){return String(n).padStart(w,'0')}
function clean(s){return String(s||'').trim().toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'')||'x'}
function csvCell(v){v=String(v==null?'':v);return /[",\n]/.test(v)?'"'+v.replace(/"/g,'""')+'"':v}

const COLS=['filename','time_iso','label','crop','plant_id','disease_name','label_source','distance_cm','light','camera_state','flash','frame_setting','quality','width','height','bytes','grab_ms','fetch_ms','rssi_dbm','burst_id','burst_index','notes'];

function render(){
  const h=rows.filter(r=>r.label==='healthy').length,d=rows.filter(r=>r.label==='diseased').length;
  $('nH').textContent=h;$('nD').textContent=d;$('nT').textContent=rows.length;
  const last=rows.slice(-8).reverse();
  $('tbl').innerHTML='<tr><th>file</th><th>label</th><th>crop</th><th>plant</th><th>KB</th></tr>'+
    last.map(r=>'<tr><td>'+r.filename+'</td><td>'+r.label+'</td><td>'+r.crop+'</td><td>'+r.plant_id+'</td><td>'+(r.bytes/1024).toFixed(0)+'</td></tr>').join('');
}

function formOK(){
  const lab=document.querySelector('input[name=label]:checked');
  if(!lab){say('Choose Healthy or Diseased first.',true);return null}
  if(!$('fCrop').value.trim()){say('Type the crop.',true);return null}
  if(!$('fPlant').value.trim()){say('Type a plant ID.',true);return null}
  return lab.value;
}

async function grabOne(label,burstId,burstIdx){
  const t0=performance.now();
  const r=await fetch('/capture?'+Date.now(),{cache:'no-store'});
  if(!r.ok)throw new Error('camera error '+r.status);
  const blob=await r.blob();
  const fetchMs=performance.now()-t0;
  const seq=rows.length+1;
  const fname=clean(label)+'_'+clean($('fCrop').value)+'_'+clean($('fPlant').value)+'_'+pad(seq,4)+'.jpg';
  const row={filename:fname,time_iso:new Date().toISOString(),label:label,crop:$('fCrop').value.trim(),plant_id:$('fPlant').value.trim(),
    disease_name:$('fDis').value.trim(),label_source:$('fSrc').value,distance_cm:$('fDist').value,light:$('fLight').value,camera_state:$('fState').value,
    flash:status.flash||0,frame_setting:status.frame||'',quality:status.quality||'',width:r.headers.get('X-Frame-W')||'',height:r.headers.get('X-Frame-H')||'',
    bytes:blob.size,grab_ms:r.headers.get('X-Capture-Ms')||'',fetch_ms:fetchMs.toFixed(1),rssi_dbm:status.rssi||'',burst_id:burstId||'',burst_index:burstIdx||'',notes:$('fNotes').value.trim()};
  const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=fname;document.body.appendChild(a);a.click();
  setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove()},4000);
  const th=$('thumb');th.src=URL.createObjectURL(blob);th.style.display='block';
  rows.push(row);saveRows();render();
  return row;
}

$('bCap').onclick=async()=>{
  if(busy)return;const label=formOK();if(!label)return;busy=true;saveForm();
  try{const row=await grabOne(label);say('Saved '+row.filename+' ('+(row.bytes/1024).toFixed(0)+' KB)')}
  catch(e){say(String(e.message||e),true)}busy=false;refreshStatus();
};
$('bBurst').onclick=async()=>{
  if(busy)return;const label=formOK();if(!label)return;busy=true;saveForm();
  const n=Math.max(2,Math.min(20,parseInt($('bN').value)||5)),gap=Math.max(0.3,parseFloat($('bGap').value)||1);
  const bid='B'+pad(rows.length+1,4);
  try{for(let i=1;i<=n;i++){say('Burst '+bid+': picture '+i+' of '+n+'...');await grabOne(label,bid,i);if(i<n)await new Promise(r=>setTimeout(r,gap*1000))}
    say('Burst '+bid+' done: '+n+' pictures')}
  catch(e){say(String(e.message||e),true)}busy=false;refreshStatus();
};
$('bCsv').onclick=()=>{
  if(!rows.length){say('No rows yet.',true);return}
  const lines=[COLS.join(',')].concat(rows.map(r=>COLS.map(c=>csvCell(r[c])).join(',')));
  const blob=new Blob([lines.join('\n')+'\n'],{type:'text/csv'});
  const a=document.createElement('a');a.href=URL.createObjectURL(blob);
  a.download='manifest_'+new Date().toISOString().slice(0,16).replace(/[:T]/g,'-')+'.csv';document.body.appendChild(a);a.click();a.remove();
};
$('bUndo').onclick=()=>{if(rows.length&&confirm('Remove the last row? (Delete that picture file from Downloads yourself.)')){const r=rows.pop();saveRows();render();say('Removed row for '+r.filename+'. Delete the file from Downloads.')}};
$('bClear').onclick=()=>{if(rows.length&&confirm('Clear ALL rows? Download the manifest first!')&&confirm('Really clear all '+rows.length+' rows?')){rows=[];saveRows();render()}};

loadForm();render();refreshStatus();setInterval(refreshStatus,4000);
['fCrop','fPlant','fDis','fSrc','fDist','fLight','fState'].forEach(i=>$(i).addEventListener('change',saveForm));
document.querySelectorAll('input[name=label]').forEach(r=>r.addEventListener('change',saveForm));
</script></body></html>)HTML";
