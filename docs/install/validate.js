// SPDX-License-Identifier: GPL-3.0-only
import { productOf, logicalImage } from './fm1pkg.js';
export const STOCK_SHA256 = 'db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a';
export const MAX_FILE = 4 * 1024 * 1024;
export async function inspectPackage(raw, name, kind, subtle = globalThis.crypto.subtle) {
  if (!(raw instanceof Uint8Array)) throw new Error('Invalid file data.');
  if (raw[0]===0 && raw[1]===97 && raw[2]===115 && raw[3]===109) throw new Error('RFM1 / WASM is browser-only. Select a hardware FWSC instead.');
  if (!/\.fwsc$/i.test(name)) throw new Error('Select an FM-1 .fwsc file.');
  if (raw.length<960 || raw.length>MAX_FILE) throw new Error('Unexpected FWSC size.');
  const product=productOf(raw);
  if (!/^FM-1_\d{1,10}$/.test(product)) throw new Error('Not an FM-1 package: '+JSON.stringify(product));
  const digest=await subtle.digest('SHA-256',raw);
  const sha=Array.from(new Uint8Array(digest),b=>b.toString(16).padStart(2,'0')).join('');
  if (kind==='stock' && sha!==STOCK_SHA256) throw new Error('Not the verified official FM-1 V15 file. Download it from the link below.');
  if (kind==='custom' && sha===STOCK_SHA256) throw new Error('This is official V15. Use Return to official firmware.');
  return {name,product,sha,size:raw.length,image:logicalImage(raw),stock:kind==='stock'};
}
export function isOTA(id) {return /^ota-/i.test(id.model);}
export function eligible(port) {return port.state!=='disconnected' && /fm-1|felucca|ota|composite|sinco|usb-midi/i.test(port.name||'');}
