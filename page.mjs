// SPDX-License-Identifier: GPL-3.0-only
import {assemble,allLessons} from "./collection.mjs";
import {fit,wrap} from "./wrap.mjs";
import {checkPlayer,findDevice,install,midi} from "./sender.mjs";

const el=id=>document.getElementById(id);
const status=text=>el("lesson-status").textContent=text;
const preview=el("preview-catalog");
const send=el("tater-send");
const controls=el("controls"), firmware=el("firmware-controls");
const combined=!!el("check-go");
let selected, device, loaded=false, connecting=false, sending=false;
let selectionId, selectionTitle;
let checkingPack=null;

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
if (published()) {
  installCount();
  window.addEventListener("tater-install",({detail})=>{
    if (["attempt","started","cancelled","failed","unverified","done"].includes(detail))
      installCount("install-"+detail);
  });
  el("check-go")?.addEventListener("click",()=>installCount("check-device"));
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
    combined && name==="firmware"?"2. Send your lessons":"Send your lessons";
  el("learn-next").hidden=name!=="complete";
}
function navigate() {
  const target=document.getElementById(location.hash.slice(1));
  if (target) {
    for (let parent=target;parent;parent=parent.parentElement)
      if (parent.tagName==="DETAILS") parent.open=true;
  }
  if (target?.tagName==="DETAILS") target.scrollIntoView();
  if (target===el("tater-course") || target===el("lesson-catalog")) stage("lessons");
  if (target===el("install")) stage("firmware");
}
window.addEventListener("hashchange",navigate);
navigate();

function update() {
  // The upstream firmware controls lock during backup, flash and restore.
  const working=el("check-go")?.disabled && el("pkg-file")?.disabled;
  controls.disabled=!loaded || connecting || sending || !!working;
  firmware.disabled=sending || connecting || !!preview;
  el("connect").hidden=combined || !!device;
  send.hidden=!combined && !device;
  send.disabled=!selected || (!combined && !device) || !!preview || controls.disabled;
  el("port-status").hidden=!device;
}
if (!preview && el("done")) {
  new MutationObserver(update).observe(el("pkg-file"),{attributes:true,attributeFilter:["disabled"]});
  window.addEventListener("tater-device",({detail:unit})=>{
    const requested=checkingPack;
    checkingPack=null;
    disconnect();
    if (!unit) {
      stage("firmware"); update();
      if (requested) el("check-go").focus();
      return;
    }
    connect(unit);
    if (requested && requested===selected && device) send.click();
    else el("course-title").focus();
  });
}
function add(parent,tag,text) {
  const node=document.createElement(tag);
  node.textContent=text; parent.append(node);
  return node;
}
function showCatalog(courses) {
  const params=new URLSearchParams(location.search);
  const requested=params.get("pack") ?? (params.get("lang")==="fr" ? courses.find(c=>c.language==="fr")?.id : null);
  const initial=courses.find(c=>c.id===requested) ?? courses[0];
  const list=el("lesson-titles");
  function choose(course,explicit=false) {
    selected=null;
    selectionTitle=course.title;
    selectionId=/^[a-z0-9][a-z0-9_-]{0,63}$/.test(course.id) ? course.id : "custom";
    list.replaceChildren();
    list.lang=course.language || "en";
    for (const lesson of course.lessons) add(list,"li",lesson.title);
    const description=el("selected-description");
    description.textContent=course.description || "";
    description.lang=list.lang;
    description.hidden=!course.description;
    el("pack-language").hidden=course.language!=="fr";
    el("tater-bar").value=0;
    status("");
    // The complete selection always comes from one pack, including its font.
    try {
      selected=assemble(fit,allLessons([course]),wrap);
    } catch(e) { status(e.message); }
    update();
    if (explicit) {
      stage("lessons");
      lessonCount("selected",selectionId);
      if (location.protocol!=="file:") {
        const url=new URL(location.href);
        url.searchParams.delete("lang");
        url.searchParams.set("pack",course.id);
        url.hash="tater-course";
        history.replaceState(null,"",url);
      }
    }
  }
  for (const course of courses) {
    const row=add(el("catalog"),"label","");
    row.className="pack-choice";
    const radio=add(row,"input","");
    radio.type="radio";
    radio.name="pack";
    radio.value=course.id;
    radio.checked=course===initial;
    radio.onchange=()=>{
      if (radio.checked && !controls.disabled) choose(course,true);
    };
    const name=add(row,"span","");
    name.className="pack-name";
    add(name,"strong",course.title).lang=course.language || "en";
    const authors=[...new Set(course.lessons.map(l=>l.author).filter(Boolean))];
    if (authors.length) add(name,"span","By "+authors.join(", "));
    const language=course.language==="fr"?"French (Français)":"English";
    const n=course.lessons.length;
    add(row,"span",n+(n===1?" lesson":" lessons")+" · "+language).className="pack-details";
  }
  loaded=true;
  choose(initial);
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
  el("dialog-message").textContent=`Send ${selectionTitle} (${count} ${count===1?"lesson":"lessons"}) to your FM-1? This replaces all lessons and resets progress. Your music stays on the FM-1.`;
  dialog.returnValue="";
  dialog.showModal();
  return new Promise(resolve=>dialog.addEventListener("close",()=>resolve(dialog.returnValue==="send"),{once:true}));
}
send.onclick=async()=>{
  if (preview || controls.disabled || send.disabled) return;
  // Direct entry at step 2 still runs the full, read-only firmware check.
  // Only an exact match can open the usual pack replacement confirmation.
  if (!device) {
    const check=el("check-go");
    if (!check || check.disabled) { status("Use Chrome or Edge on HTTPS or localhost."); return; }
    checkingPack=selected;
    status("Checking your FM-1…");
    check.click();
    return;
  }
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
