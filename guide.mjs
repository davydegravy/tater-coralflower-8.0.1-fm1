// SPDX-License-Identifier: GPL-3.0-only
import {Updater as CoralFlowerUpdater} from "./fm1ota.js";
import {findDevice} from "./sender.mjs";

// Upstream takes the first reply. Reject ambiguous hardware before every
// lookup, including a fresh check before a write and after a restart.
export class Updater extends CoralFlowerUpdater {
  async find(filter) {
    const pair=findDevice(this.access);
    if (this.switchFrom) {
      if (!pair || pair.input!==this.switchFrom.input || pair.output!==this.switchFrom.output ||
          pair.input.name!==pair.output.name)
        throw Error("The FM-1 changed. Check it again.");
      return new CoralFlowerUpdater({inputs:[pair.input],outputs:[pair.output]}).find(filter);
    }
    return super.find(filter);
  }
  async install(image, product, step) {
    return super.install(image, product, (phase, value)=>{
      if (this.switchFrom && phase==="start") {
        const pair=findDevice(this.access);
        if (value!==this.switchFrom.identity || pair?.input!==this.switchFrom.input ||
            pair?.output!==this.switchFrom.output)
          throw Error("The FM-1 changed. Check it again.");
        this.switchFrom=null; // The loader reconnects on a new USB port.
      }
      step?.(phase,value);
    });
  }
}

// The upstream updater supplies the identity. MIDI names can outlive a firmware.
export function route(unit, version) {
  if (!unit) return "missing";
  if (unit.loader) return "recovery";
  // Only the exact normal-mode source and target verified in the FM-1 trial.
  if (version==="8.0.1-c4dev9" && unit.kind==="sloop" && unit.identity==="FM-1_900" &&
      unit.version==="FELUCCA SLOOP 2.8.5") return "switch";
  if (unit.verdict!=="allow") return unit.kind==="sloop"?"sloop":"blocked";
  return unit.kind==="coralflower" && unit.version==="CoralFlower "+version ? "lessons":"install";
}

export function sameDevice(before, now, version) {
  const mode=route(before,version);
  return (mode==="install" || mode==="switch") && route(now,version)===mode
    && before.identity===now.identity && before.version===now.version
    && !!before.input?.id && !!before.output?.id
    && before.input.id===now.input.id && before.output.id===now.output.id;
}

export function guide(unit, version, installed=false) {
  const at=id=>document.getElementById(id);
  const mode=route(unit,version);
  const ready=mode==="lessons";
  at("install").dataset.device=mode;
  at("firmware-title").textContent=ready?"1. TATER is ready":"1. Install TATER";
  at("check-hint").hidden=!!unit;
  at("check-go").textContent=unit?"Check again":"Check my FM-1";
  at("switching").open=mode==="sloop";
  at("switching").hidden=mode!=="sloop";
  at("resume-ok").checked=false;
  if (ready) {
    at("unit").hidden=false;
    at("unit").textContent=installed?"Your FM-1 restarted with TATER. Keep it connected for lessons.":
      "TATER for CoralFlower is already installed. You can send lessons now.";
  } else if (mode==="switch") {
    at("unit").className="unit";
    at("unit").textContent="SLOOP 2.8.5 detected. Leave it running and keep USB connected.";
  } else if (mode==="sloop") {
    at("unit").className="unit";
    at("unit").textContent="This installer only supports switching directly from SLOOP 2.8.5 in normal mode. Nothing has changed.";
  } else if (mode==="recovery") {
    at("unit").textContent="Update mode detected. If you deliberately started in MIDI Mode, restart normally and check again.";
  } else if (mode==="install" && unit.identity==="FM-1_015") {
    at("unit").textContent="Your FM-1 is running the factory V15 software. Leave it on the OSC screen. You can install here.";
  }
  window.dispatchEvent(new CustomEvent("tater-device",{detail:ready?unit:null}));
}
