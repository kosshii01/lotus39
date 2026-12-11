#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse, hashlib, json, shutil, subprocess, tempfile, re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
REF='885100f027356014b42a1d9c7d9902eb3ac41801'
URL='https://github.com/konsumer/foma.git'
IMAGE='konsumer/foma-toolchain'
def run(*args,cwd=None):
 print('+',*args,flush=True); subprocess.run(args,cwd=cwd,check=True)
def get(*args,cwd=None):return subprocess.check_output(args,cwd=cwd,text=True).strip()
def main():
 p=argparse.ArgumentParser();p.add_argument('--bank',required=True,type=Path);p.add_argument('--out',required=True,type=Path);p.add_argument('--foma-ref',default=REF);p.add_argument('--target',action='store_true');p.add_argument('--native-wasm',action='store_true');a=p.parse_args()
 out=a.out.resolve();bank=a.bank.resolve()
 if a.target and a.native_wasm:p.error('Target requires the Docker toolchain')
 if out.exists():p.error('Output directory exists')
 if ROOT==out or ROOT in out.parents:p.error('Keep private output outside the repository')
 if not bank.is_file():p.error('Missing bank.h')
 if not re.fullmatch(r'[0-9a-fA-F]{40}',a.foma_ref):p.error('Use a reviewed full commit SHA')
 with tempfile.TemporaryDirectory(prefix='lotus-foma-') as tmp:
  w=Path(tmp)/'foma';run('git','clone','--no-checkout',URL,str(w));run('git','checkout','--detach',a.foma_ref,cwd=w)
  rev=get('git','rev-parse','HEAD',cwd=w)
  if any(f.relative_to(w/'src').as_posix()!='main.c' for f in (w/'src').rglob('*.c')):raise RuntimeError('Unexpected upstream app files; review before replacing')
  for f in ('main.c','codec.h'):shutil.copy2(ROOT/'src'/f,w/'src'/f)
  (w/'src/bank.h').write_text('#define LOTUS_PRIVATE_BANK 1\n'+bank.read_text())
  shutil.copy2(ROOT/'firmware.json',w/'firmware.json')
  run('python3',str(ROOT/'tools/patch_foma_lcd.py'),str(w))
  run('python3',str(ROOT/'tools/patch_foma_controls.py'),str(w))
  entry='import sys,json,time;sys.path.insert(0,"tools");import build as b;c=b.config();b.build_site();n=b.build_wasm(c);(b.SITE/"build.json").write_text(json.dumps(dict(id=str(time.time_ns()),name=c["name"],version=c["version"],identity=c["product"],wasm=True,fwsc=False,ok=True,log="Emulator-only preview; no installable package.")))'
  digest=None
  if a.native_wasm:run('python3','-c',entry,cwd=w)
  else:
   run('docker','pull','--platform','linux/amd64',IMAGE);digest=get('docker','image','inspect','--format','{{index .RepoDigests 0}}',IMAGE)
   cmd=['docker','run','--rm','--init','--platform','linux/amd64','-v',f'{w}:/work','-w','/work',digest,'python3']
   run(*cmd,*(['tools/build.py'] if a.target else ['-c',entry]))
  web=w/'build/web';status=json.loads((web/'build.json').read_text())
  assert status['wasm'] and (web/'firmware.wasm').read_bytes()[:4]==b'\0asm'
  if a.target:assert status['fwsc'] and (web/'firmware.fwsc').is_file()
  out.mkdir(parents=True);shutil.copytree(web,out/'emu')
  shutil.copytree(w,out/'source',ignore=shutil.ignore_patterns('.git','build','__pycache__'))
  meta=dict(foma_commit=rev,toolchain=digest,bank_sha256=hashlib.sha256(bank.read_bytes()).hexdigest(),wasm_sha256=hashlib.sha256((web/'firmware.wasm').read_bytes()).hexdigest(),target=a.target,identity=status.get('identity'))
  (out/'build-info.json').write_text(json.dumps(meta,indent=2))
  if a.target:
   fw=out/'emu/firmware.fwsc'
   fw.rename(out/'UNVERIFIED_DO_NOT_FLASH.fwsc')
   status['fwsc']=False;status['ok']=False;status['log']='Experimental target package withheld from web installer until hardware and recovery tests.'
   (out/'emu/build.json').write_text(json.dumps(status))
  print('Built:',out,'\nServe emu/ over local HTTP. No device flashed.')
if __name__=='__main__':main()
