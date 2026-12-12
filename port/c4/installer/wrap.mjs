// SPDX-License-Identifier: GPL-3.0-only
export const fit = "CF8.0.1-TATER";
const limit = 0xc000;
function crc(bytes) {
  let v = -1;
  for (const b of bytes) {
    v ^= b;
    for (let i=0; i<8; i++) v = (v>>>1) ^ ((v&1) ? 0xedb88320 : 0);
  }
  return ~v >>> 0;
}
export function wrap(content) {
  const size = 64+content.length, bytes = new Uint8Array(size);
  const h = new DataView(bytes.buffer);
  bytes.set([84,67,70,52,1,64]);
  bytes.set(new TextEncoder().encode(fit),8);
  h.setUint32(24,size,true);
  h.setUint32(28,crc(content),true);
  h.setUint32(32,2,true);
  h.setUint32(36,crc(bytes.subarray(0,36)),true);
  bytes.set(content,64);
  for (let at=3840; at<size; at+=4096) {
    if (bytes[at+6]===65 && bytes[at+7]===84 && (bytes[at] || bytes[at+1]))
      throw Error("This selection resembles an updater record. Change the selection.");
  }
  return {bytes,size,limit};
}
