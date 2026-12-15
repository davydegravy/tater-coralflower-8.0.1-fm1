// SPDX-License-Identifier: GPL-3.0-only
import {assemble,allLessons} from "./collection.mjs";
import {picker} from "./picker.mjs";
import {fit,wrap} from "./wrap.mjs";
import {checkPlayer,findDevice,install,midi} from "./sender.mjs";

const el=id=>document.getElementById(id);
const status=text=>el("lesson-status").textContent=text;
const preview=el("preview-catalog");
const mix=el("mix-toggle"), choice=el("course-choice"), send=el("tater-send");
const controls=el("controls"), firmware=el("firmware-controls");
let selected, device, loaded=false, connecting=false, sending=false;
let selectionId;

// Use the pixel endpoint so no third-party script runs with MIDI access.
// Send only fixed actions and public catalog keys, never page parameters or device data.
const publicPath="/tater-coralflower-8.0.1-fm1/";
function published() {
  return !preview && location.origin==="https://davydegravy.github.io" &&
    [publicPath,publicPath+"index.html"].includes(location.pathname);
}
async function count(site,event) {
  try {
    if (!published() || !navigator.onLine) return;
    const query=new URLSearchParams({p:event??publicPath,rnd:Math.random().toString(36).slice(2)});
    if (event) query.set("e","true");
    else {
      query.set("t",document.title);
      if (/^https?:\/\//i.test(document.referrer)) {
        const from=new URL(document.referrer);
        if (from.origin!==location.origin) query.set("r",from.origin);
      }
    }
    await fetch(`https://${site}.goatcounter.com/count?${query}`,{
      mode:"no-cors",credentials:"omit",referrerPolicy:"no-referrer",cache:"no-store",keepalive:true
    });
  } catch {
    // Blocking statistics must never interrupt setup or a transfer.
  }
}
const installCount=event=>count("tater-coralflower",event);
const lessonCount=(action,id)=>count("tater-lessons","coralflower/"+action+(id?"/"+id:""));
function catalogKey(course,chosen) {
  if (!course?.id || !/^[a-z0-9][a-z0-9_-]{0,63}$/.test(course.id)) return "custom";
  if (!chosen) return course.id;
  if (chosen.some(item=>item.course!==course)) return "custom";
  if (chosen.length===course.lessons.length) return course.id;
  if (chosen.length!==1) return "custom";
  return course.id+"/lesson-"+(course.lessons.indexOf(chosen[0].lesson)+1);
}

if (published()) {
  installCount();
  window.addEventListener("tater-install",({detail})=>{
    if (["attempt","started","cancelled","failed","unverified","done"].includes(detail))
      installCount("install-"+detail);
  });
  el("check-go")?.addEventListener("click",()=>installCount("check-device"));
  el("credits").addEventListener("toggle",()=>{
    if (el("credits").open) lessonCount("credits",selectionId);
  });
  document.addEventListener("click",event=>{
    const link=event.target.closest("a");
    if (link?.matches('#firmware-download, #firmware-mirror, #firmware-controls a[download][href^="firmware/"]'))
      installCount("firmware-download");
    const action=link?.dataset.lessonAction;
    if (action==="lesson-guide" || action==="video-guide") lessonCount(action);
  });
  if (typeof IntersectionObserver==="function") {
    const views=new IntersectionObserver(entries=>{
      for (const {target,isIntersecting} of entries) {
        if (!isIntersecting) continue;
        views.unobserve(target);
        lessonCount("view/"+target.id);
      }
    });
    for (const id of ["lesson-catalog","create-lessons","tater-course"]) views.observe(el(id));
  }
}

function stage(name) {
  el("install").dataset.stage=name;
  el("course-title").textContent=name==="complete"?"Your lessons are ready":
    "Send your lessons";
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
  controls.disabled=!loaded || connecting || sending || !!working;
  firmware.disabled=sending || connecting || !!preview;
  el("connect").hidden=!!device;
  send.hidden=!device;
  send.disabled=!selected || !device || controls.disabled;
  el("port-status").hidden=!device;
}
if (!preview && el("done")) {
  new MutationObserver(update).observe(el("pkg-file"),{attributes:true,attributeFilter:["disabled"]});
  window.addEventListener("tater-device",({detail:unit})=>{
    disconnect();
    if (!unit) {
      stage("firmware"); update();
      return;
    }
    connect(unit);
    el("course-title").focus();
  });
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
  let selection=null, mixId;
  function change() {
    choice.disabled=mix.checked;
    el("mix-lessons").hidden=!mix.checked;
    el("capacity").hidden=mix.checked;
    const course=courses[choice.selectedIndex];
    selectionId=mix.checked?mixId:catalogKey(course);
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
      lessonCount("selected",selectionId);
      stage("lessons"); location.hash="tater-course"; el("course-title").focus();
    };
    credits(course);
  });
  el("course-picker").hidden=courses.length<2;
  mix.onchange=choice.onchange=()=>{
    change();
    lessonCount(mix.checked?"picker-open":"selected",selectionId);
  };
  picker(el("picker"),fit,courses,wrap,(result,chosen)=>{
    selection=result;
    const previous=mixId;
    mixId=result?catalogKey(chosen?.[0]?.course,chosen):undefined;
    if (mix.checked) {
      change();
      if (mixId && mixId!==previous) lessonCount("selected",mixId);
    }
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

function present({access,input,output}) {
  return access.inputs.get(input.id)===input && access.outputs.get(output.id)===output &&
    input.state!=="disconnected" && output.state!=="disconnected";
}
function disconnect() {
  if (device) device.access.onstatechange=null;
  device=null;
  update();
}
function connect(unit) {
  if (!present(unit)) { status("Connect your FM-1 again."); return; }
  device=unit;
  unit.access.onstatechange=()=>{
    if (device!==unit || present(unit)) return;
    disconnect();
    if (!sending && el("learn-next").hidden) status("Your FM-1 disconnected. Connect it again to send lessons.");
  };
  el("port-status").textContent="Connected to TATER for CoralFlower.";
  stage("lessons"); status(""); update();
}
el("connect").onclick=async()=>{
  if (preview || controls.disabled) return;
  // On the combined page both entry points use the same hardware check.
  if (el("check-go")) {
    el("check-go").click();
    el("check-go").focus();
    return;
  }
  connecting=true; update(); status("Checking your FM-1…");
  try {
    if (!navigator.requestMIDIAccess) throw Error("Use Chrome or Edge on HTTPS or localhost.");
    const unit=findDevice(await navigator.requestMIDIAccess({sysex:true}));
    if (!unit) throw Error("No FM-1 found. Turn it on normally, connect USB and try again.");
    await checkPlayer(midi(unit.input,unit.output,2500));
    connect(unit);
  } catch(e) {
    status(e.name==="NotAllowedError"?"Allow MIDI access in your browser, then try again.":e.message);
  } finally { connecting=false; update(); }
};
function approve(count) {
  const dialog=el("tater-dialog");
  el("dialog-message").textContent=`Send ${count} ${count===1?"lesson":"lessons"} to your FM-1? This replaces all lessons and resets progress. Your music stays on the FM-1.`;
  dialog.returnValue="";
  dialog.showModal();
  return new Promise(resolve=>dialog.addEventListener("close",()=>resolve(dialog.returnValue==="send"),{once:true}));
}
send.onclick=async()=>{
  if (preview || controls.disabled || send.disabled) return;
  const unit=device, pack=selected, id=selectionId;
  lessonCount("send-attempt",id);
  sending=true; update(); el("tater-bar").value=0;
  try {
    status("Checking your FM-1…");
    const exchange=midi(unit.input,unit.output);
    const ok=await install(pack.bytes,frame=>{
      if (device!==unit || !present(unit)) throw Error("Your FM-1 disconnected. Connect it again.");
      return exchange(frame);
    },async()=>{
      const accepted=await approve(pack.count);
      lessonCount(accepted?"send-confirmed":"send-cancelled",id);
      return accepted;
    },fraction=>{
      el("tater-bar").value=100*fraction;
      status("Sending "+Math.floor(100*fraction)+"%");
    });
    if (ok) {
      lessonCount("send-done",id);
      installCount("lessons-sent/"+id);
      stage("complete"); el("tater-bar").value=100;
    }
    status(ok?"Lessons loaded.":"Cancelled. Nothing changed.");
  } catch(e) { lessonCount("send-failed",id); disconnect(); status(e.message); }
  finally { sending=false; update(); }
};
