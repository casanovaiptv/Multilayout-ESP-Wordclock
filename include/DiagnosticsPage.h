#pragma once
namespace diagnostics {
static const char page[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Systemlog · Wortuhr</title>
<style>
body{margin:4vw auto;padding:0 5%;max-width:920px;background:#10202b;color:#eff8ff;font:16px/1.5 system-ui}
a,small{color:#86e5ce}h1{margin:.5em 0}nav{display:flex;flex-wrap:wrap;gap:10px}
button,select{font:inherit;border:1px solid #547485;background:#203947;color:inherit;padding:.45em .8em;border-radius:6px;cursor:pointer}
button:hover{border-color:#86e5ce}pre{background:#09161e;border-radius:10px;padding:1em;white-space:pre-wrap;overflow-wrap:anywhere;line-height:1.75}#state{color:#ffcb84}
</style>
<a href="/" id="home">← Wortuhr</a>
<h1>Diagnose / Systemlog</h1>
<p id="stats"></p>
<nav><select id="level" aria-label="Meldungen"><option value="">Alle Meldungen</option>
<option value="INFO">Info</option><option value="WARN">Warnungen</option><option value="ERROR">Fehler</option></select>
<button id="download">Ansicht speichern</button><button id="erase">Alle Logs löschen</button></nav>
<p id="state" role="status">Lade …</p>
<small>Neueste zuerst · + Sekunden seit Start · Aktualisierung alle 3 Sekunden</small>
<pre id="lines"></pre>
<script>
const el=id=>document.getElementById(id);
el('home').href='http://'+location.hostname+'/';
let data='',busy=false;
function render(){
 const level=el('level').value;
 const rows=data.split('\n');
 el('stats').textContent=rows.shift();
 el('lines').textContent=rows.filter(row=>!level||!row.includes('[')||row.includes('['+level+']')).join('\n');
}
async function refresh(clear=false){
 if(busy)return;
 busy=true;
 el('erase').disabled=true;
 try{
  if(clear){
   const result=await fetch('/diagnose/clear',{method:'POST',headers:{'X-WC-Clear':'yes'}});
   if(!result.ok)throw Error('Löschen fehlgeschlagen');
   data='';render();
  }
  const response=await fetch('/diagnose/log',{cache:'no-store'});
  if(!response.ok)throw Error('Log nicht verfügbar');
  data=await response.text();render();el('state').textContent='';
 }catch(e){el('state').textContent=e.message+' – erneuter Abruf folgt.'}
 finally{busy=false;el('erase').disabled=false}
}
el('level').onchange=render;
el('erase').onclick=()=>{if(confirm('Alle Meldungen im RAM und Flash löschen?'))refresh(true)};
el('download').onclick=()=>{
 const link=document.createElement('a');
 link.href=URL.createObjectURL(new Blob([el('stats').textContent+'\n'+el('lines').textContent],{type:'text/plain;charset=utf-8'}));
 link.download='wortuhr-log.txt';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1000);
};
refresh();setInterval(()=>{if(!document.hidden)refresh()},3000);
</script></html>)HTML";
}
