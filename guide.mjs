// SPDX-License-Identifier: GPL-3.0-only
import {Updater as CoralFlowerUpdater} from "./fm1ota.js";
import {findDevice} from "./sender.mjs";

// Upstream takes the first reply. Reject ambiguous hardware before every
// lookup, including a fresh check before a write and after a restart.
export class Updater extends CoralFlowerUpdater {
  async find(filter) {
    findDevice(this.access);
    return super.find(filter);
  }
}

// The upstream updater supplies the identity. MIDI names can outlive a firmware.
export function route(unit, version) {
  if (!unit) return "missing";
  if (unit.loader) return "recovery";
  if (unit.verdict!=="allow") return unit.kind==="sloop"?"sloop":"blocked";
  return unit.kind==="coralflower" && unit.version==="CoralFlower "+version ? "lessons":"install";
}

export function sameDevice(before, now, version) {
  return route(before,version)==="install" && route(now,version)==="install"
    && before.identity===now.identity && before.version===now.version
    && !!before.input?.id && !!before.output?.id
    && before.input.id===now.input.id && before.output.id===now.output.id;
}

export function guide(unit, version, installed=false) {
  const at=id=>document.getElementById(id);
  const mode=route(unit,version);
  const ready=mode==="lessons";
  at("install").dataset.device=mode;
  at("firmware-title").textContent=ready?"TATER is ready":
    mode==="install"?"Install TATER for CoralFlower":"Check your FM-1";
  at("check-hint").hidden=!!unit;
  at("check-go").textContent=unit?"Check again":"Check my FM-1";
  at("switching").open=mode==="sloop";
  at("switching").hidden=mode!=="sloop";
  at("resume-ok").checked=false;
  if (ready) {
    at("unit").hidden=false;
    at("unit").textContent=installed?"Your FM-1 restarted with TATER. Keep it connected for lessons.":
      "TATER for CoralFlower is already installed. You can send lessons now.";
  } else if (mode==="sloop") {
    at("unit").textContent="SLOOP is running. Direct installation is unsupported. Nothing has been changed.";
  } else if (mode==="recovery") {
    at("unit").textContent="Update mode detected. If you deliberately started in MIDI Mode, restart normally and check again.";
  } else if (mode==="install" && unit.identity==="FM-1_015") {
    at("unit").textContent="Your FM-1 is running the factory V15 software. Leave it on the OSC screen. You can install here.";
  }
  window.dispatchEvent(new CustomEvent("tater-device",{detail:ready?unit:null}));
}
