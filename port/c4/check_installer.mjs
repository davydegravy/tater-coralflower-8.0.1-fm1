// SPDX-License-Identifier: GPL-3.0-only
// Run the actual generated site modules without physical MIDI access.
import assert from "node:assert/strict";
import {readFileSync,writeFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {spawn} from "node:child_process";
import {pathToFileURL} from "node:url";
import {once} from "node:events";
const [, ,root,sim]=process.argv, site=root+"/site/";
const moduleAt=name=>import(pathToFileURL(site+name+".mjs"));
const {picker}=await moduleAt("picker");
const {assemble,allLessons}=await moduleAt("collection");
const {fit,wrap}=await moduleAt("wrap");
const {install}=await moduleAt("sender");
const raw=readFileSync(site+"courses.json"), courses=JSON.parse(raw);
assert(readFileSync(site+"index.html","utf8").includes(createHash("sha256").update(raw).digest("hex")));
assert.equal(courses[0].credits[0].about,"Rhythms from home");
assert.equal(courses[0].credits[0].videos[0].url,"https://youtu.be/abcdefghijk");
class Element {
  constructor(tag) { this.tag=tag; this.children=[]; this.value=""; }
  append(x) { this.children.push(x); }
  add(o) { this.value ||= o.value; }
  setAttribute() {}
  replaceChildren() { this.children=[]; }
  find(tag) { return [...(this.tag===tag?[this]:[]),...this.children.flatMap(c=>c instanceof Element?c.find(tag):[])]; }
}
globalThis.document={createElement:tag=>new Element(tag)};
globalThis.Option=class { constructor(label,value) { this.value=value; } };
const ui=new Element("root");
let result;
picker(ui,fit,courses,wrap,r=>result=r);
const [all,clear]=ui.find("button"), [by]=ui.find("select"), [search]=ui.find("input");
const check=i=>{const c=ui.find("input")[1+i]; c.checked=true; c.onchange();};
assert.equal(result,null);
check(0); assert.equal(result.count,2);
clear.onclick(); by.value="author"; by.onchange(); check(2); assert.equal(result.count,3);
clear.onclick(); by.value="lesson"; by.onchange(); search.value="Orbit"; search.oninput();
assert.equal(ui.find("input").length,2); check(0); assert.equal(result.count,1);
writeFileSync(root+"/orbit.tcf4",result.bytes);
all.onclick(); assert.equal(result.count,4);
assert.match(ui.find("p")[0].textContent,/bytes free/);
const bytes=result.bytes;
assert.deepEqual(Buffer.from(bytes),readFileSync(root+"/mix.tcf4"));
const items=allLessons(courses);
const big=structuredClone(courses[0]);
big.lessons[0].record=Buffer.alloc(40000,1).toString("base64");
assert.throws(()=>assemble(fit,allLessons([big]),wrap),/Over capacity/);
assert.throws(()=>assemble(fit,Array(64).fill(items[0]),wrap),/63/);
const tooBig=new Element("root");
picker(tooBig,fit,[big],wrap,r=>result=r);
tooBig.find("button")[0].onclick();
assert.equal(result,null); assert.match(tooBig.find("p")[0].textContent,/Over capacity/);
let ops=[];
await assert.rejects(install(bytes,async frame=>{
  ops.push(frame[8]);
  return [...frame.slice(0,4),5,0,...new TextEncoder().encode("TCF4\x04"+fit+"\0"),...Array(8).fill(0)];
},()=>true),/support required/);
assert.deepEqual(ops,[5]);
const child=spawn(sim,["rpc"],{stdio:["pipe","pipe","inherit"]});
const input=child.stdout[Symbol.asyncIterator]();
async function exchange(frame) {
  ops.push(frame[8]);
  const head=Buffer.alloc(4); head.writeUInt32LE(frame.length);
  child.stdin.write(Buffer.concat([head,Buffer.from(frame)]));
  let r=Buffer.alloc(0);
  while (r.length<4 || r.length<4+r.readUInt32LE()) {
    const {value,done}=await input.next(); assert(!done);
    r=Buffer.concat([r,value]);
  }
  return r.subarray(4);
}
try {
  ops=[];
  assert.equal(await install(bytes,exchange,()=>false),false);
  assert.deepEqual(ops,[5]);
  assert(await install(bytes,exchange,()=>true));
  assert.deepEqual(ops.slice(1,3),[5,1]); assert.equal(ops.at(-1),3);
  const closed=once(child,"close"); child.stdin.end();
  assert.equal((await closed)[0],0);
} finally { if (child.exitCode===null) child.kill(); }
console.log("PASS picker selections, search, limits, consent, old firmware refusal and browser sender to native dispatcher");
