#pragma once
#include "Image81.h"

namespace service81 {
static const char head[] =
    R"HTML(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Time Grid · Service</title>
<style>body{background:#101820;color:#eef;font:17px system-ui;max-width:34rem;margin:5vh auto;padding:1rem}a,output{color:#69ecc6}label,button,output{display:block;margin:1rem 0}input,select,button{font:inherit;padding:.45rem;max-width:100%;box-sizing:border-box}button{background:#69ecc6;border:0;border-radius:.4rem}input[type=url]{width:100%}</style>
<nav>TIME GRID · <a href="/update">Update</a> · <a href="/grundeinstellungen">Grundeinstellungen</a></nav>)HTML";

bool allowed() {
#if WEB_PROTECTED
    return httpServer.authenticate(WEB_USER, WEB_PASSWORD);
#else
    return true;
#endif
}
bool confirmed() {
    return allowed() && httpServer.arg("confirm") == "yes" &&
           httpServer.header("X-TimeGrid") == "confirm";
}
void page(bool basic) {
    if (!allowed())
        return httpServer.requestAuthentication();
    httpServer.sendHeader("Cache-Control", "no-store");
    httpServer.sendHeader("X-Frame-Options", "DENY");
    String html(head);
    if (basic) {
        auto p = basicSettingsLocked ? permanentBasicSettings
                                     : eeprom::captureBasicSettings();
        html +=
            R"HTML(<h1>Grundeinstellungen</h1><p>Speichern startet die Uhr neu. Die Werte bleiben nach einem Werksreset erhalten und das normale Menü bleibt ausgeblendet.</p><form id="form"><label>Front <select name="layout">)HTML";
#define X(name, id, var) html += "<option value='" #id "'>" #name "</option>";
        CLOCK_TYPES_LIST
#undef X
        html +=
            R"HTML(</select></label><label>Aufbau <select name="build"><option>Normal</option><option>Doppelt M1</option><option>Doppelt</option><option>Dreifach</option><option>Vierfach</option></select></label>
<label>Verkabelung <select name="wire"><option>Z-Type</option><option>S-Type</option><option>S-Type für Dummies</option><option>Altbestand · Extra-LED ohne Mäander</option></select></label>
<label>Ring-LEDs <input required name="count" type="number" min="1" max="200"></label><label>Nullpunkt <input required name="offset" type="number" min="0" max="199"></label><label>WPS-GPIO <input required name="pin" type="number" min="0" max="255"></label><div id="checks"></div><button>Dauerhaft speichern</button></form>
<output></output><script>
const f=document.querySelector('form'),v=[)HTML";
        for (unsigned n :
             {unsigned(p.layout), unsigned(p.build), unsigned(p.variants),
              unsigned(p.ringCount), unsigned(p.ringOffset), unsigned(p.flags),
              unsigned(p.wpsPin)})
            html += String(n) + ",";
        html += R"HTML(];
const [layout,build,variants,count,offset,flags,pin]=v;
f.layout.value=layout; f.build.selectedIndex=build; f.wire.selectedIndex=[0,3,1,2][variants>>4];
f.count.value=count;f.offset.value=offset;f.pin.value=pin;
const boxes=['Minuten rückwärts','Vertikal spiegeln','Horizontal spiegeln','Achsen tauschen','Sekundenring aktiv','Ring rückwärts','Alte Verkabelung','WPS aktiv'].map((name,i)=>{
const l=document.createElement('label'),b=document.createElement('input');b.type='checkbox';b.checked=!!((i<4?variants:flags)&[1,2,4,8,1,2,4,16][i]);l.append(b,name);document.querySelector('#checks').append(l);return b});
f.onsubmit=async e=>{e.preventDefault();if(!confirm('Grundeinstellungen dauerhaft überschreiben und neu starten?'))return;
const data=new URLSearchParams(new FormData(f));data.set('build',f.build.selectedIndex);
data.set('variants',boxes.slice(0,4).reduce((a,b,i)=>a+(b.checked?1<<i:0),[0,32,48,16][f.wire.selectedIndex]));
data.set('flags',boxes.slice(4).reduce((a,b,i)=>a+(b.checked?[1,2,4,16][i]:0),0));data.set('confirm','yes');
try{document.querySelector('output').textContent=await (await fetch('/grundeinstellungen',{method:'POST',headers:{'X-TimeGrid':'confirm'},body:data})).text()}catch{document.querySelector('output').textContent='Verbindung verloren. Nach Neustart Werte prüfen.'}};
</script>)HTML";
    } else {
        html += R"HTML(<h1>Firmware-Update</h1><p>Zielgerät · )HTML";
        html += image81::target;
        html +=
            R"HTML(</p><p>Nur passende Time-Grid-Anwendungsdateien mit Gerätekennung verwenden. Während des Updates die Stromversorgung angeschlossen lassen.</p>
<label>Lokale BIN-Datei <input type=file accept=".bin" id=file></label><button id=local>Datei installieren</button>
<label>GitHub-Link zum aktuellen Time-Grid-Release <input type=url id=url placeholder="https://github.com/…/releases/download/…"></label><button id=remote>Von GitHub installieren</button><output></output>
<script>
const el=id=>document.getElementById(id),out=document.querySelector('output');
async function install(remote){
const buttons=document.querySelectorAll('button');buttons.forEach(b=>b.disabled=true);
try{
let file=el('file').files[0],name=file?.name,source;
if(remote){
const u=new URL(el('url').value.trim());
const match=u.pathname.match(/^\/casanovaiptv\/Multilayout-ESP-Wordclock\/releases\/download\/(v[0-9.]+)\/(TimeGrid-ESP32(?:-S3)?-v[0-9.]+(?:-Matter)?\.bin)$/);
if(u.origin!=='https://github.com'||!match||!['TimeGrid-ESP32-'+match[1]+'.bin','TimeGrid-ESP32-S3-'+match[1]+'-Matter.bin'].includes(match[2]))throw Error('Ungültiger Time-Grid-Release-Link.');
name=match[2];source='https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/'+name;
}
if(!name||!name.endsWith('.bin'))throw Error('Bitte eine BIN-Datei auswählen.');
if(!confirm(name+' installieren und Uhr neu starten?'))return;
if(remote){out.textContent='Lade Firmware vom GitHub-Pages-Spiegel …';const r=await fetch(source,{redirect:'error',cache:'no-store'});if(!r.ok)throw Error('Release nicht auf dem Spiegel. Lokale BIN verwenden.');file=await r.blob()}
const data=new FormData();data.append('firmware',file,name);out.textContent='Firmware wird geprüft und installiert …';
const r=await fetch('/update?confirm=yes',{method:'POST',headers:{'X-TimeGrid':'confirm'},body:data});out.textContent=await r.text();
}catch(e){out.textContent=e.message}finally{buttons.forEach(b=>b.disabled=false)}}
el('local').onclick=()=>install(false);el('remote').onclick=()=>install(true);
</script>)HTML";
    }
    httpServer.send(200, "text/html; charset=utf-8", html);
}

bool field(const char *key, uint8_t &value) {
    String s = httpServer.arg(key);
    if (!s.length() || s.length() > 3)
        return false;
    for (size_t i = 0; i < s.length(); ++i)
        if (s[i] < '0' || s[i] > '9')
            return false;
    if (s.toInt() > 255)
        return false;
    value = s.toInt();
    return true;
}
void restart() {
    httpServer.send(200, "text/plain; charset=utf-8",
                    "Erfolgreich. Die Uhr startet neu.");
    delay(500);
    ESP.restart();
}
void save() {
    if (!confirmed())
        return httpServer.send(403, "text/plain", "Bestätigung fehlt");
    basicSettings::Profile p;
    uint8_t count, offset;
    if (!field("layout", p.layout) || !field("build", p.build) ||
        !field("variants", p.variants) || !field("flags", p.flags) ||
        !field("pin", p.wpsPin) || !field("count", count) ||
        !field("offset", offset))
        return httpServer.send(400, "text/plain", "Ungültige Eingabe");
    p.ringCount = count;
    p.ringOffset = offset;
    if (!p.valid() || !isValidClockTypeDef(p.layout) ||
        hardwareSettings::canonicalLayout(p.layout) != p.layout ||
        ((p.flags & hardwareSettings::WpsEnabled) && !wpsPinAllowed(p.wpsPin)))
        return httpServer.send(400, "text/plain",
                               "Profil oder WPS-Pin ungültig");
    if (!eeprom::saveBasicSettings(p.sealed()))
        return httpServer.send(500, "text/plain", "Speichern fehlgeschlagen");
    eeprom::restoreBasicSettings();
    if (!eeprom::write())
        return httpServer.send(500, "text/plain",
                               "Profil gespeichert, aktive Werte nicht "
                               "übernommen. Bitte erneut speichern.");
    restart();
}
image81::Check check;
bool writing = false, complete = false;
void cancel() {
    if (writing)
        Update.abort();
    writing = complete = false;
}
void upload() {
    auto &u = httpServer.upload();
    switch (u.status) {
    case UPLOAD_FILE_START:
        cancel();
        check = image81::Check{};
        if (allowed() && httpServer.header("X-TimeGrid") == "confirm" &&
            u.name == "firmware" && u.filename.endsWith(".bin"))
            writing = Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH);
        break;
    case UPLOAD_FILE_WRITE:
        if (writing && (!check.append(u.buf, u.currentSize) ||
                        Update.write(u.buf, u.currentSize) != u.currentSize))
            cancel();
        break;
    case UPLOAD_FILE_END:
        complete = writing && check.found && check.total == u.totalSize;
        if (!complete)
            cancel();
        break;
    case UPLOAD_FILE_ABORTED:
        cancel();
        break;
    }
}
void finish() {
    if (!allowed() || httpServer.header("X-TimeGrid") != "confirm" ||
        !complete || !Update.end(true)) {
        cancel();
        return httpServer.send(
            400, "text/plain; charset=utf-8",
            "Update abgelehnt. Zielgerät, Kennung, Dateigröße und BIN prüfen.");
    }
    writing = complete = false;
    restart();
}
void routes() {
#ifndef WC_DIAGNOSTICS
    const char *headers[] = {"X-TimeGrid"};
    httpServer.collectHeaders(headers, 1);
#endif
    httpServer.on("/update", HTTP_GET, []() { page(false); });
    httpServer.on("/update", HTTP_POST, finish, upload);
    httpServer.on("/grundeinstellungen", HTTP_GET, []() { page(true); });
    httpServer.on("/grundeinstellungen", HTTP_POST, save);
}
} // namespace service81
