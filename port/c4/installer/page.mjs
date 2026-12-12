// SPDX-License-Identifier: GPL-3.0-only
import {picker} from "./picker.mjs";
import {fit,wrap} from "./wrap.mjs";
import {install,midi} from "./sender.mjs";
const el=id=>document.getElementById(id), status=text=>el("status").textContent=text;
let selected, access;
function update() {
  el("send").disabled=!(selected && access && el("input").value && el("output").value);
}
function credits(course) {
  const area=el("credits");
  const add=(tag,text,url)=>{
    const node=document.createElement(tag);
    node.textContent=text;
    if (url) { node.href=url; node.target="_blank"; node.rel="noopener noreferrer"; }
    area.append(node);
  };
  add("h3",course.title);
  if (!course.credits.length) add("p",[...new Set(course.lessons.map(l=>l.author))].join(", ") || "No byline");
  for (const c of course.credits) {
    add("strong",c.name);
    if (c.about) add("p",c.about);
    if (c.channel) { add("a","YouTube channel",c.channel); add("br",""); }
    for (const video of c.videos) { add("a",video.title,video.url); add("br",""); }
  }
}
try {
  const response=await fetch("courses.json",{cache:"no-store"});
  const data=await response.arrayBuffer();
  const hash=new Uint8Array(await crypto.subtle.digest("SHA-256",data));
  if (!response.ok || Array.from(hash,b=>b.toString(16).padStart(2,"0")).join("")!==
      document.querySelector('meta[name="catalog"]').content) throw Error("Lesson catalog changed. Reload the installer.");
  const courses=JSON.parse(new TextDecoder().decode(data));
  courses.forEach(credits);
  picker(el("picker"),fit,courses,wrap,result=>{selected=result; update(); status("");});
} catch (e) { status(e.message); el("controls").disabled=true; }
el("input").onchange=el("output").onchange=update;
el("connect").onclick=async()=>{
  try {
    if (!navigator.requestMIDIAccess) throw Error("Use a Web MIDI browser on HTTPS or localhost.");
    access=await navigator.requestMIDIAccess({sysex:true});
    for (const role of ["input","output"]) {
      const field=el(role);
      field.replaceChildren(new Option("Choose a port",""));
      for (const port of access[role+"s"].values()) field.add(new Option(port.name,port.id));
    }
    el("ports").hidden=false; update(); status("");
  } catch (e) { status(e.message); }
};
el("send").onclick=async()=>{
  const input=access.inputs.get(el("input").value), output=access.outputs.get(el("output").value);
  el("controls").disabled=true;
  try {
    if (!input || !output) throw Error("Reconnect and find MIDI ports again.");
    status("Checking collection support…");
    const ok=await install(selected.bytes,midi(input,output),
      ()=>confirm("Replace all lessons and reset progress on "+output.name+" with "+selected.count+" selected lessons?"),
      fraction=>status("Sending "+Math.floor(100*fraction)+"%"));
    status(ok?"Lessons loaded. Open Lessons on the FM-1.":"Cancelled. Nothing changed.");
  } catch (e) { status(e.message); }
  finally { el("controls").disabled=false; update(); }
};
