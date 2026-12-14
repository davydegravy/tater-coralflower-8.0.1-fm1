// SPDX-License-Identifier: GPL-3.0-only
import {assemble,allLessons} from "./collection.mjs";
import {picker} from "./picker.mjs";
import {fit,wrap} from "./wrap.mjs";
import {install,midi} from "./sender.mjs";

const el=id=>document.getElementById(id);
const status=text=>el("lesson-status").textContent=text;
const preview=el("preview-catalog");
const mix=el("mix-toggle"), choice=el("course-choice"), send=el("tater-send");
const controls=el("controls"), firmware=el("firmware-controls");
let selected, access, loaded=false, sending=false;

function stage(name) {
  el("install").dataset.stage=name;
  el("course-title").textContent=name==="complete"?"Your lessons are ready":
    name==="lessons"?"Next, send your lessons":"2. Send your lessons";
  el("learn-next").hidden=name!=="complete";
}
function navigate() {
  const target=document.getElementById(location.hash.slice(1));
  if (target) {
    for (let parent=target;parent;parent=parent.parentElement)
      if (parent.tagName==="DETAILS") parent.open=true;
  }
  if (target?.tagName==="DETAILS") target.scrollIntoView();
  if (target===el("tater-course")) stage("lessons");
  if (target===el("install")) stage("firmware");
}
window.addEventListener("hashchange",navigate);
navigate();

function update() {
  // The upstream firmware controls lock during backup, flash and restore.
  const working=el("check-go")?.disabled && el("pkg-file")?.disabled;
  controls.disabled=!loaded || sending || !!working;
  firmware.disabled=sending || !!preview;
  send.disabled=!(selected && access && el("input").value && el("output").value);
}
if (!preview && el("done")) {
  new MutationObserver(()=>{
    if (!el("done").hidden) {
      stage("lessons");
      el("course-title").focus();
    }
  }).observe(el("done"),{attributes:true,attributeFilter:["hidden"]});
  new MutationObserver(update).observe(el("pkg-file"),{attributes:true,attributeFilter:["disabled"]});
}
function add(parent,tag,text) {
  const node=document.createElement(tag);
  node.textContent=text; parent.append(node);
  return node;
}
function credits(course) {
  const area=el("bylines");
  add(area,"h3",course.title);
  if (!course.credits.length) add(area,"p",[...new Set(course.lessons.map(l=>l.author).filter(Boolean))].join(", ") || "No byline");
  for (const c of course.credits) {
    const block=add(area,"div",""); block.className="author-credit";
    add(block,"strong",c.name);
    if (c.about) add(block,"p",c.about);
    const link=(text,url)=>{
      const a=add(block,"a",text);
      a.href=url; a.target="_blank"; a.rel="noopener noreferrer";
    };
    if (c.channel) link("YouTube channel",c.channel);
    for (const video of c.videos) link(video.title,video.url);
  }
}
function showCatalog(courses) {
  const items=allLessons(courses);
  let selection=null;
  function change() {
    choice.disabled=mix.checked;
    el("mix-lessons").hidden=!mix.checked;
    el("capacity").hidden=mix.checked;
    const course=courses[choice.selectedIndex];
    el("selected-course").textContent=mix.checked?"Your collection":course.title;
    selected=null;
    if (mix.checked) selected=selection;
    else {
      try {
        selected=assemble(fit,items.filter(x=>x.course===course),wrap);
        el("capacity").textContent=`${selected.count} selected · ${(selected.limit-selected.size).toLocaleString()} bytes free`;
      } catch(e) { el("capacity").textContent=e.message; }
    }
    if (!el("learn-next").hidden) stage("lessons");
    el("tater-bar").value=0;
    status(""); update();
  }
  courses.forEach((course,i)=>{
    choice.add(new Option(course.title,course.id));
    const entry=add(el("catalog"),"article",""); entry.className="catalog-entry";
    add(entry,"h3",course.title);
    const names=[...new Set(course.lessons.map(x=>x.author).filter(Boolean))];
    if (names.length) add(entry,"p","By "+names.join(", ")).className="catalog-meta";
    const list=add(entry,"ol",""); list.className="course-parts";
    for (const l of course.lessons) add(list,"li",l.title);
    const button=add(entry,"button",course.lessons.length===1?"Choose this lesson":"Choose this course");
    button.type="button";
    button.onclick=()=>{
      if (controls.disabled) return;
      choice.selectedIndex=i; mix.checked=false; change();
      stage("lessons"); location.hash="tater-course"; el("course-title").focus();
    };
    credits(course);
  });
  el("course-picker").hidden=courses.length<2;
  mix.onchange=choice.onchange=change;
  picker(el("picker"),fit,courses,wrap,result=>{
    selection=result;
    if (mix.checked) change();
  });
  loaded=true; change();
}
async function load() {
  let data;
  if (preview) {
    data=Uint8Array.from(atob(preview.textContent),c=>c.charCodeAt(0));
    el("setup-status").textContent="Preview only. Explore the lessons without connecting your FM-1.";
    el("connect").disabled=true;
  } else {
    if (location.protocol==="file:") throw Error("Open preview.html to browse offline. For transfers use HTTPS or localhost.");
    const response=await fetch("courses.json",{cache:"no-store"});
    if (!response.ok) throw Error("Could not load the lessons.");
    data=await response.arrayBuffer();
  }
  const hash=new Uint8Array(await crypto.subtle.digest("SHA-256",data));
  if (Array.from(hash,b=>b.toString(16).padStart(2,"0")).join("")!==
      document.querySelector('meta[name="catalog"]').content) throw Error("Lesson catalog changed. Reload the installer.");
  showCatalog(JSON.parse(new TextDecoder().decode(data)));
}
try { await load(); }
catch(e) { loaded=false; status(e.message); update(); }

el("connect").onclick=async()=>{
  if (preview || controls.disabled) return;
  try {
    if (!navigator.requestMIDIAccess) throw Error("Use Chrome or Edge on HTTPS or localhost.");
    access=await navigator.requestMIDIAccess({sysex:true});
    for (const role of ["input","output"]) {
      const field=el(role);
      field.replaceChildren(new Option("Choose a port",""));
      for (const port of access[role+"s"].values()) field.add(new Option(port.name,port.id));
    }
    stage("lessons"); el("ports").hidden=false; update(); status("");
  } catch(e) { status(e.message); }
};
function approve(name,count) {
  const dialog=el("tater-dialog");
  el("dialog-message").textContent=`Send ${count} ${count===1?"lesson":"lessons"} to ${name}? This replaces all lessons and resets progress. Your music stays on the FM-1.`;
  dialog.returnValue="";
  dialog.showModal();
  return new Promise(resolve=>dialog.addEventListener("close",()=>resolve(dialog.returnValue==="send"),{once:true}));
}
send.onclick=async()=>{
  if (preview || controls.disabled || send.disabled) return;
  const input=access.inputs.get(el("input").value), output=access.outputs.get(el("output").value);
  const pack=selected;
  sending=true; update(); el("tater-bar").value=0;
  try {
    if (!input || !output) throw Error("Reconnect and find MIDI ports again.");
    status("Checking collection support…");
    const ok=await install(pack.bytes,midi(input,output),()=>approve(output.name,pack.count),fraction=>{
      el("tater-bar").value=100*fraction;
      status("Sending "+Math.floor(100*fraction)+"%");
    });
    if (ok) { stage("complete"); el("tater-bar").value=100; }
    status(ok?"Lessons loaded.":"Cancelled. Nothing changed.");
  } catch(e) { status(e.message); }
  finally { sending=false; update(); }
};
