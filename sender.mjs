// SPDX-License-Identifier: GPL-3.0-only
import {fit,wrap} from "./wrap.mjs";
const prefix = [125,70,76,90], ascii = s => [...new TextEncoder().encode(s)];
const number = i => [0,7,14,21,28].map(shift => (i>>>shift)&127);
function pack7(data) {
  const out = [];
  for (let at=0; at<data.length; at+=7) {
    const part=data.subarray(at,at+7);
    out.push(part.reduce((m,b,i)=>m|((b>>7)<<i),0),...part.map(b=>b&127));
  }
  return out;
}

async function request(exchange,op,data=[]) {
  const r=await exchange([...prefix,...ascii("TCF4"),op,...data]);
  const header=[...prefix,op,0,...ascii("TCF4"),op===5?5:1,...ascii(fit),0];
  if (r.length!==header.length+8 || header.some((v,i)=>i!==5 && v!==r[i]))
    throw Error("Collection support required. Check the FM-1 and update the fitted firmware.");
  if (r[5]) throw Error(r[5]===2 ? "Leave the lesson, stop playback and release the keys." :
    "The FM-1 refused this transfer. Status "+r[5]);
  const tail=r.slice(header.length);
  return {at:Array.from(tail.slice(0,5)).reduce((v,b,i)=>v+b*2**(7*i),0),mounted:tail[5],active:tail[7]};
}

// A discovery reply is the only proof a lesson-only page needs. No writes.
export const checkPlayer=exchange=>request(exchange,5);

export async function install(bytes,exchange,approve,progress=()=>{}) {
  const expected=wrap(bytes.subarray(64));
  if (bytes.length<76 || bytes.length>expected.limit || bytes.some((b,i)=>expected.bytes[i]!==b))
    throw Error("Invalid collection size or checksum.");
  const probe=await checkPlayer(exchange);
  if (!(await approve())) return false;
  if (probe.active) await request(exchange,4);
  let started=false;
  try {
    const begin=await request(exchange,1,pack7(bytes.subarray(0,64)));
    started=true;
    if (!begin.active || begin.at!==64) throw Error("Unexpected start position.");
    for (let at=64; at<bytes.length; at+=256) {
      const part=bytes.subarray(at,at+256);
      const ack=await request(exchange,2,[...number(at),...pack7(part)]);
      if (!ack.active || ack.at!==at+part.length) throw Error("Transfer position mismatch.");
      progress(ack.at/bytes.length);
    }
    const done=await request(exchange,3);
    if (!done.mounted || done.active) throw Error("Collection did not mount.");
    return true;
  } catch (e) {
    if (started) {
      try { await request(exchange,4); } catch {}
      throw Error(e.message+" Replacement started. Send the whole selection again.");
    }
    throw e;
  }
}

export function midi(input,output,timeout=12000) {
  return frame => new Promise((resolve,reject)=>{
    function finish(error,data) {
      clearTimeout(timer);
      input.removeEventListener("midimessage",receive);
      if (error) reject(error); else resolve(data);
    }
    function receive({data}) {
      if (data[0]===240 && data.at(-1)===247 && prefix.every((b,i)=>data[i+1]===b))
        finish(null,data.slice(1,-1));
    }
    const timer=setTimeout(()=>finish(Error("No reply. Check the USB cable and start the FM-1 normally.")),timeout);
    input.addEventListener("midimessage",receive);
    try { output.send([240,...frame,247]); } catch (e) { finish(e); }
  });
}

// The Mac may have remembered the first firmware's name. Only the player
// reply (or the full installer's verified identity) can establish a connection.
export function findDevice(access) {
  const candidates=ports=>[...ports.values()].filter(p=>p.state!=="disconnected" &&
    /\bfm[- ]?1(?![0-9])|coralflower|sloop|felucca|choralroot/i.test(p.name));
  const inputs=candidates(access.inputs), outputs=candidates(access.outputs);
  if (inputs.length>1 || outputs.length>1)
    throw Error("More than one FM-1 found. Leave just the one you want connected and try again.");
  if (!inputs.length || !outputs.length)
    return null;
  return {access,input:inputs[0],output:outputs[0]};
}
