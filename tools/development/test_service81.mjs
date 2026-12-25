import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
import vm from "node:vm";

const header = readFileSync("include/Service81.h","utf8");
const html = [...header.matchAll(/R"HTML\(([\s\S]*?)\)HTML"/g)].map(m=>m[1]).join("");
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m=>new vm.Script(m[1]));
assert.equal(scripts.length,2);
const link = "https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases/download/v6.0.0/TimeGrid-ESP32-v6.0.0.bin";
const elements = {url:{value:link},file:{files:[]},local:{},remote:{}};
const output = {}, calls = [];
let accept = false;
const context = {
    URL, FormData, document:{
        getElementById:id=>elements[id],querySelector:()=>output,querySelectorAll:()=>[]
    },
    confirm:()=>accept,
    fetch:async (url,options)=>{
        calls.push(url);
        if(options.method==="POST")assert.equal(options.headers["X-TimeGrid"],"confirm");
        return {ok:true,blob:async()=>new Blob(["test"]),text:async()=>"ok"};
    }
};
scripts[1].runInNewContext(context);
await elements.remote.onclick();
assert.equal(calls.length,0);
accept=true;
for (const value of [link.replace("github.com","example.org"),link.replace("/v6.0.0/","/v6.0/")]) {
    elements.url.value=value;
    await elements.remote.onclick();
    assert.equal(calls.length,0);
}
elements.url.value=link;
await elements.remote.onclick();
assert.deepEqual(calls,["https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/TimeGrid-ESP32-v6.0.0.bin","/update?confirm=yes"]);
assert.equal(output.textContent,"ok");
