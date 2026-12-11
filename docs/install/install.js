// SPDX-License-Identifier: GPL-3.0-only
import {Updater} from './fm1ota.js';
import {inspectPackage,MAX_FILE,isOTA,eligible} from './validate.js';
const $=id=>document.getElementById(id);
let access=null, selected=null, device=null, busy=false;
let kind='custom';
const pick=$('file'), install=$('write'), status=$('status'), log=$('log'), progress=$('progress'), consent=$('consent'), resume=$('resume');
const setStatus=(s,error=false)=>{status.textContent=s;status.classList.toggle('error',error);};
const append=s=>{log.textContent+=s+'\n';log.scrollTop=log.scrollHeight;};
class SingleUpdater extends Updater {
  async find(filter) {
    const inputs=[...this.access.inputs.values()].filter(eligible);
    if(inputs.length>1) throw new Error('Multiple possible FM-1 MIDI inputs. Disconnect other MIDI devices and leave only one FM-1 attached.');
    if(inputs.length===1){
      const outputs=[...this.access.outputs.values()].filter(o=>o.state!=='disconnected');
      const matches=outputs.filter(o=>o.name===inputs[0].name);
      if(matches.length>1 || (matches.length===0 && !(outputs.length===1 && eligible(outputs[0])))) throw new Error('Cannot identify one matching FM-1 MIDI output. Disconnect other MIDI gear.');
    }
    return super.find(filter);
  }
}
function validDevice(d){return d&&(d.id.model==='FM-1'||isOTA(d.id));}
function refresh(){
  $('choose-custom').disabled=busy;
  $('choose-stock').disabled=busy;
  pick.disabled=busy;
  $('connect').disabled=busy;
  consent.disabled=busy||!selected;
  resume.disabled=busy||!device||!isOTA(device.id);
  install.disabled=busy||!selected||!device||!consent.checked||(isOTA(device.id)&&!resume.checked);
  install.textContent=selected?.stock?'Restore selected official firmware':'Write selected FWSC';
  $('device').textContent=device?device.id.text+' · '+device.name:'Not checked / 未接続';
  $('selection').hidden=!selected;
  $('mode').textContent=kind==='stock'?'Official V15 / 純正復帰':'Local FM-1 FWSC / ローカルCFW';
}
function locked(b){busy=b;refresh();}
function resetSelection(){selected=null;consent.checked=false;resume.checked=false;progress.value=0;refresh();}
function choose(k){if(busy)return;kind=k;pick.value='';resetSelection();setStatus('Select a local .fwsc file / ファイルを選択');pick.click();}
$('choose-custom').onclick=()=>choose('custom');
$('choose-stock').onclick=()=>choose('stock');
pick.onchange=async()=>{
  resetSelection();const f=pick.files?.[0];if(!f){setStatus('No file selected.');return;}
  locked(true);
  try {
    if(f.size>MAX_FILE)throw new Error('File exceeds 4 MiB.');
    selected=await inspectPackage(new Uint8Array(await f.arrayBuffer()),f.name,kind);
    $('filename').textContent=selected.name;
    $('product').textContent=selected.product;
    $('size').textContent=selected.size.toLocaleString()+' bytes';
    $('sha').textContent=selected.sha;
    $('validation').textContent=selected.stock?'SHA-256 matches the upstream official V15 reference.':'FM-1 identity recognized. This is not a safety or authenticity certification.';
    setStatus('File ready. Connect/check the FM-1, then confirm before writing.');
  }catch(e){selected=null;setStatus(e.message,true);}
  finally{locked(false);}
};
async function midi(){
  if(!navigator.requestMIDIAccess)throw new Error('Web MIDI is unavailable. Use desktop Chrome or Edge over HTTPS.');
  if(!access){
    access=await navigator.requestMIDIAccess({sysex:true});
    if(!access.sysexEnabled){access=null;throw new Error('Allow MIDI SysEx access in browser settings.');}
    access.onstatechange=()=>{if(!busy){device=null;consent.checked=false;resume.checked=false;setStatus('MIDI connection changed. Check the FM-1 again.');refresh();}};
  }
  return access;
}
async function detect(up){
  const d=await up.find();
  if(!d)throw new Error('FM-1 not found. Check the USB data cable and close other MIDI apps.');
  const result={id:d.id,name:d.name};
  d.link.close();
  if(!validDevice(result))throw new Error('Unexpected device identity: '+result.id.text);
  return result;
}
$('connect').onclick=async()=>{
  if(busy)return;device=null;consent.checked=false;resume.checked=false;locked(true);
  try{setStatus('Checking FM-1 / 接続確認中');device=await detect(new SingleUpdater(await midi(),append));
    setStatus(isOTA(device.id)?'Update loader found. Select the same interrupted package, or verified stock for recovery. Enable recovery confirmation.':'FM-1 detected. No firmware has been written.');
  }catch(e){setStatus(e.message,true);}
  finally{locked(false);}
};
consent.onchange=refresh;resume.onchange=refresh;
const messages={start:'Starting update',verify:'Device checking package',loader:'Waiting for update loader',write:'Writing — DO NOT unplug',reboot:'Waiting for reboot',done:'Device identity verified'};
install.onclick=async()=>{
  if(install.disabled)return;
  const p=selected,expected=device,allowResume=resume.checked;
  if(!p||!expected||!consent.checked)return;
  if(!confirm('Write '+p.name+' ('+p.product+') to '+expected.id.text+'? Do not disconnect USB during the update.'))return;
  locked(true);progress.value=0;log.textContent='';
  try{
    const up=new SingleUpdater(await midi(),append);
    const current=await detect(up);
    if(current.id.text!==expected.id.text||current.name!==expected.name)throw new Error('Device changed since the connection check. Check again.');
    const total=74+Math.ceil(p.image.length/512);
    const step=(k,a)=>{
      append(k+' '+(a??''));
      setStatus(messages[k]||k);
      if(k==='verify')progress.value=Math.min(94,100*a/total);
      if(k==='write')progress.value=Math.min(98,100*(74+a)/total);
      if(k==='done')progress.value=100;
    };
    let identity;
    if(isOTA(current.id)){
      if(!allowResume)throw new Error('Explicit recovery confirmation required.');
      if(!await up.resume(p.image,step))throw new Error('Update did not finish. Reconnect and use recovery with the correct package.');
      setStatus('Checking firmware after reboot');
      await new Promise(r=>setTimeout(r,3000));
      const back=await up.waitFor(id=>!isOTA(id),40000);
      if(!back)throw new Error('Write reported complete, but the device has not returned. Power-cycle only after the write has finished and check the identity.');
      identity=back.id.text;back.link.close();
      if(identity!==p.product)throw new Error('Write reported complete, but returned identity '+identity+' differs from '+p.product+'. Verify before using.');
    }else{
      identity=await up.install(p.image,p.product,step);
    }
    progress.value=100;
    setStatus('Completed. Device reports '+identity+'. / 完了・機種ID確認済み');
  }catch(e){setStatus('Update not verified: '+e.message,true);append(String(e.stack||e));}
  finally{device=null;consent.checked=false;resume.checked=false;locked(false);}
};
window.addEventListener('beforeunload',e=>{if(busy){e.preventDefault();e.returnValue='';}});
refresh();
