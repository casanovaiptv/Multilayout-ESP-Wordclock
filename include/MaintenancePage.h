#pragma once
namespace maintenance {
static const char page[] PROGMEM = R"TG(<!doctype html>
<html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Time Grid · Wartung</title>
<style>
*{box-sizing:border-box}body{background:#0d141b;color:#eff6fa;font:16px/1.5 system-ui;margin:2em auto;padding:0 16px;max-width:620px}
nav,a{color:#7aebd2}nav{display:flex;gap:18px;flex-wrap:wrap}h1{font-size:1.55em}h2{font-size:1.12em;margin:0}
section,form{padding:18px;background:#17242f;border:1px solid #334956;border-radius:14px;margin:16px 0}
input,select,button{background:#101820;color:inherit;border:1px solid #587180;border-radius:7px;font:inherit;padding:9px;max-width:100%}
input:not([type=checkbox]),select{display:block;width:100%}input[type=checkbox]{accent-color:#70e8cd;width:18px;height:18px}
label,button{display:block;margin-top:12px}button{background:#70e8cd;color:#10212c;font-weight:650;cursor:pointer}button:disabled{opacity:.5}
#save{background:#ffc876}output{display:block;color:#ffda99;overflow-wrap:anywhere;position:sticky;bottom:0;background:#0d141b;padding:10px 0}
</style>
<button type="button" id="clock-home">← Zurück zur Wortuhr</button>
<nav style="margin-top:16px">TIME GRID <a href="/update">Update</a><a href="/grundeinstellungen">Grundeinstellungen</a></nav>
<h1 id="title">Wartung</h1><p id="device"></p>
<main id="updates" hidden>
<section id="online" hidden><h2>GitHub-Update</h2>
<p>Der Browser überträgt die aktuelle stabile Version an deine Uhr. Seite offen lassen und Stromversorgung nicht trennen.</p>
<button id="latest">Neueste Version prüfen</button>
<label>GitHub-Link zum aktuellen Release oder zur BIN-Datei<input id="url" type="url" placeholder="https://github.com/…"></label>
<button id="link">Update per Link</button></section>
<section><h2>Lokale Firmware</h2><label>Passende Anwendungsdatei (.bin)<input id="file" type="file" accept=".bin"></label>
<button id="local">Datei installieren</button></section></main>
<form id="basic" hidden>
<h2>Festgeschriebenes Profil</h2>
<label>Front, 11 × 10<select id="layout"></select></label>
<label>Aufbau<select id="build"></select></label>
<label>Verkabelung<select id="wire"></select></label>
<div id="variants"></div>
<label><input id="ring" type="checkbox"> Sekundenring</label>
<label>Anzahl LEDs<input id="count" type="number" min="1" required></label>
<label>Nullpunkt ab 0<input id="offset" type="number" min="0" required></label>
<label><input id="reverse" type="checkbox"> Laufrichtung umkehren</label>
<label><input id="wps" type="checkbox"> WPS aktiv</label>
<label>WPS-Taster (GPIO)<input id="pin" type="number" min="0" max="255" required></label>
<p>Die Werte bleiben im normalen Menü verborgen und werden nach einem Werksreset wiederhergestellt.</p>
<button id="save">Dauerhaft ersetzen und neu starten</button></form>
<output id="msg" role="status">Laden …</output>
<script>
'use strict';
const el=id=>document.getElementById(id), say=t=>el('msg').textContent=t;
el('clock-home').onclick=()=>{
 const home=new URL('/',location.href);
 home.port='';
 location.assign(home.href);
};
const turkish=/(?:^|;\s*)i18next=tr(?:-|;|$)/i.test(document.cookie);
if(turkish){
 document.documentElement.lang='tr';
 document.title='Time Grid · Bakım';
 const labels={"← Zurück zur Wortuhr":"← Kelime saatine dön","TIME GRID":"TIME GRID","Update":"Güncelleme","Grundeinstellungen":"Temel ayarlar","Wartung":"Bakım","GitHub-Update":"GitHub güncellemesi","Der Browser überträgt die aktuelle stabile Version an deine Uhr. Seite offen lassen und Stromversorgung nicht trennen.":"Tarayıcı en son kararlı sürümü saate aktarır. Sayfayı açık tutun ve gücü kesmeyin.","Neueste Version prüfen":"En son sürümü kontrol et","GitHub-Link zum aktuellen Release oder zur BIN-Datei":"Güncel sürümün veya BIN dosyasının GitHub bağlantısı","Update per Link":"Bağlantıyla güncelle","Lokale Firmware":"Yerel donanım yazılımı","Passende Anwendungsdatei (.bin)":"Uygun uygulama dosyası (.bin)","Datei installieren":"Dosyayı yükle","Festgeschriebenes Profil":"Kalıcı profil","Front, 11 × 10":"Ön panel, 11 × 10","Aufbau":"Yapı","Verkabelung":"Kablolama","Sekundenring":"Saniye halkası","Anzahl LEDs":"LED sayısı","Nullpunkt ab 0":"Sıfır noktası (0’dan itibaren)","Laufrichtung umkehren":"Yönü tersine çevir","WPS aktiv":"WPS etkin","WPS-Taster (GPIO)":"WPS düğmesi (GPIO)","Die Werte bleiben im normalen Menü verborgen und werden nach einem Werksreset wiederhergestellt.":"Bu değerler normal menüde gizlenir ve fabrika ayarlarına dönüldüğünde geri yüklenir.","Dauerhaft ersetzen und neu starten":"Kalıcı olarak değiştir ve yeniden başlat","Laden …":"Yükleniyor…"};
 const walker=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);
 while(walker.nextNode()){
  const node=walker.currentNode,key=node.data.trim();
  if(Object.prototype.hasOwnProperty.call(labels,key))node.data=node.data.replace(key,labels[key]);
 }
}
const repo='casanovaiptv/Multilayout-ESP-Wordclock';
const root='https://github.com/'+repo+'/releases';
const mirror='https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/ota/';
let state,busy=false;
async function get(url){
 const r=await fetch(url,{cache:'no-store',redirect:'error'});
 if(!r.ok)throw Error((turkish?'İstek başarısız (HTTP ':'Abruf fehlgeschlagen (HTTP ')+r.status+').');
 return r;
}
function assetFor(release,url,s3){
 const tag=release.tag_name;
 if(release.draft||release.prerelease||!/^v\d+\.\d+\.\d+$/.test(tag))throw Error((turkish?'Kararlı sürüm bulunamadı.':'Kein stabiles Release.'));
 const name=s3?'TimeGrid-ESP32-S3-'+tag+'-Matter.bin':'TimeGrid-ESP32-'+tag+'.bin';
 const direct=root+'/download/'+tag+'/'+name;
 if(url&&![direct,root+'/latest',root+'/tag/'+tag,root].includes(url))throw Error((turkish?'Bağlantı güncel sürümle veya saatle uyumlu değil.':'Link passt nicht zum aktuellen Release oder zur Uhr.'));
 const a=release.assets.find(x=>x.name===name&&x.browser_download_url===direct);
 if(!a||!/^sha256:[a-f0-9]{64}$/.test(a.digest)||a.size>state.space)throw Error((turkish?'Yazılım eksik, çok büyük veya sağlama toplamı yok.':'Firmware fehlt, ist zu groß oder hat keine Prüfsumme.'));
 return a;
}
async function send(path,body,headers={}){
 const r=await fetch(path,{method:'POST',headers:{'X-TimeGrid':'confirm',...headers},body,redirect:'error'});
 if(!r.ok)throw Error(await r.text()||(turkish?'Kayıt başarısız':'Speichern fehlgeschlagen'));
 say((turkish?'İşlem başarılı. Saat yeniden başladıktan sonra sayfayı yenileyin.':'Erfolgreich. Die Uhr startet neu. Danach Seite neu laden.'));
 return true;
}
async function install(file,hash){
 if(!file||file.size<32||file.size>state.space)throw Error((turkish?'Dosya uygun değil veya yeterli alan yok.':'Keine passende Datei oder zu wenig Platz.'));
 const h=new Uint8Array(await file.slice(0,24).arrayBuffer());
 if(h[0]!==233||h[12]+256*h[13]!==state.chip)throw Error((turkish?'ESP çipi uyumsuz veya dosya geçersiz.':'Falscher ESP-Chip oder ungültige Datei.'));
 const data=new FormData();data.append('firmware',file,'firmware.bin');
 say((turkish?'Aktarım sürüyor. Sayfayı açık tutun ve gücü kesmeyin.':'Übertragung läuft. Seite offen lassen und Strom nicht trennen.'));
 return send('/update',data,{'X-Size':String(file.size),'X-Digest':hash});
}
async function online(link){
 say((turkish?'GitHub kontrol ediliyor…':'Prüfe GitHub …'));
 const release=await (await get('https://api.github.com/repos/'+repo+'/releases/latest')).json();
 const a=assetFor(release,link,state.chip===9);
 const tag=release.tag_name;
 const current=state.version.split('.').map(Number),next=tag.slice(1).split('.').map(Number);
 const diff=next.findIndex((v,i)=>v!==current[i]);
 if(diff>=0&&next[diff]<current[diff]){say((turkish?'Yüklü sürüm daha yeni. Karşılaştırılan sürüm ':'Die installierte Version ist neuer als ')+tag+'.');return;}
 if(!link&&tag==='v'+state.version){say((turkish?'Sürüm ':'Version ')+tag+(turkish?' zaten yüklü.':' ist bereits installiert.'));return;}
 if(!confirm(a.name+(turkish?' yüklensin ve saat yeniden başlatılsın mı?':' installieren und neu starten?'))){say((turkish?'İptal edildi.':'Abgebrochen.'));return;}
 say((turkish?'İndiriliyor ':'Lade ')+a.name+' …');
 const file=await (await get(mirror+a.name)).blob();
 if(file.size!==a.size)throw Error((turkish?'İndirme tamamlanmadı.':'Download unvollständig.'));
 return install(file,a.digest.slice(7));
}
async function run(fn){
 if(busy)return;busy=true;
 try{if(await fn())return;}catch(e){say(e.message+(turkish?' Bağlantı hatası olursa yeniden başlattıktan sonra sürümü kontrol edin.':' Bei Verbindungsfehlern Version nach dem Neustart prüfen.'));}
 busy=false;
}
function edit(p){
 const options=(id,items)=>Object.entries(items).forEach(([v,t])=>el(id).add(new Option(t,v)));
 options('layout',{1:'🇨🇭 CH',2:'🇨🇭 CH V2',4:'🇬🇧 GB',7:'🇪🇸 ES',8:'🇫🇷 FR',11:'🇩🇪 DE',12:'🇩🇪 DE Alternativ',14:'🇩🇪 DE (Bayerisch)',15:'🇩🇪 DE Clock',16:'🇩🇪 DE Mrrioes',17:'🇩🇪 DE Nero',19:'🇩🇪 DE (Schwäbisch)',29:'🇮🇹 IT',30:'🇳🇱 NL',31:'🇷🇴 RO',32:'🇷🇺 RU',33:'🇸🇪 SE',34:'🇹🇷 TR'});
 options('build',['Normal','DoubleRes M1','DoubleRes','TripleRes','QuadRes']);
 options('wire',{0:'Z-Type',32:'S-Type',48:(turkish?'Kolay S tipi':'S-Type für Dummies')});
 if((p.variants&48)===16)options('wire',{16:(turkish?'Önceki özel kablolama':'Bisherige Sonderverkabelung')});
 el('wire').value=p.variants&48;
 [(turkish?'Dakika yönünü tersine çevir':'Minutenrichtung umkehren'),(turkish?'Dikey yansıt':'Vertikal spiegeln'),(turkish?'Yatay yansıt':'Horizontal spiegeln'),(turkish?'Eksenleri değiştir':'Achsen tauschen')].forEach((t,i)=>{
  const label=document.createElement('label'),box=document.createElement('input');
  box.type='checkbox';box.id='v'+i;box.checked=!!(p.variants&(1<<i));label.append(box,' '+t);el('variants').append(label);
 });
 el('count').max=p.max;
 for(const id of ['layout','build','count','offset','pin'])el(id).value=p[id];
 for(const id of ['ring','reverse','wps'])el(id).checked=p[id];
 el('basic').hidden=false;
 el('basic').onsubmit=e=>{
  e.preventDefault();
  const data={checksum:p.checksum,variants:Number(el('wire').value)};
  for(let i=0;i<4;i++)if(el('v'+i).checked)data.variants|=1<<i;
  for(const id of ['layout','build','count','offset','pin'])data[id]=Number(el(id).value);
  for(const id of ['ring','reverse','wps'])data[id]=el(id).checked;
  if(data.offset>=data.count)return say((turkish?'Sıfır noktası LED sayısından küçük olmalıdır.':'Nullpunkt muss kleiner als die LED-Anzahl sein.'));
  if(confirm((turkish?'Kalıcı temel ayarlar değiştirilsin ve saat yeniden başlatılsın mı?':'Festgeschriebene Grundeinstellungen dauerhaft ersetzen und die Uhr neu starten?')))
   run(()=>send('/grundeinstellungen',JSON.stringify(data),{'Content-Type':'application/json'}));
 };
}
async function init(){
 state=await (await get('/wartung/status')).json();
 el('device').textContent=state.board+(turkish?' · Sürüm ':' · Version ')+state.version;
 say('');
 if(location.pathname==='/grundeinstellungen'){
  el('title').textContent=(turkish?'Temel ayarlar':'Grundeinstellungen');
  if(state.locked)edit(state);else say((turkish?'Henüz kalıcı olarak kaydedilmedi. Normal menüden düzenleyin.':'Noch nicht festgeschrieben. Bitte im normalen Menü bearbeiten.'));
  return;
 }
 el('title').textContent=(turkish?'Donanım yazılımı güncellemesi':'Firmware-Update');
 el('updates').hidden=false;el('online').hidden=!state.online;
 el('latest').onclick=()=>run(()=>online(''));
 el('link').onclick=()=>{const url=el('url').value.trim();if(url)run(()=>online(url));else say((turkish?'GitHub bağlantısını girin.':'Bitte GitHub-Link eingeben.'));};
 el('local').onclick=()=>run(async()=>{
  const f=el('file').files[0];
  if(!f||!f.name.toLowerCase().endsWith('.bin'))throw Error((turkish?'Bir BIN dosyası seçin.':'Bitte eine BIN-Datei auswählen.'));
  if(confirm(f.name+(turkish?' GitHub sağlama toplamı olmadan yüklensin ve saat yeniden başlatılsın mı?':' ohne GitHub-Prüfsumme installieren und neu starten?')))return install(f,'local');
 });
}
init().catch(e=>say(e.message));
</script></html>)TG";
} // namespace maintenance
