#!/usr/bin/env python3
"""Reconstruct the exact v0.8.0 personal FWSC offline from the authorized reference bank.
Never flashes a device. The silent template itself is NOT FOR FLASHING."""
import argparse, hashlib, json, struct, importlib.util
from pathlib import Path

def require(ok,msg):
    if not ok: raise ValueError(msg)
def sha(data): return hashlib.sha256(data).hexdigest()
HERE=Path(__file__).resolve().parent
D=HERE/'template'
APP='7e0a251b353405e9ca8b20c4a9245177bd96111a64d0291541221952de4a2645'
TEMPLATE='d8f0fdf38d08f8a4ac2c75c4e13d719734ebd858a13e57edc0e5db1228e86d69'
BANK='31362aaca3414f5e8cbb9f288f56630d8fbca9714e19c717bb426beec67bc90f'
FINAL='0cde2eaeca3736ce51f8f4df9cf85e84e5aa8ccf6a7389a295a54cd95d4709e3'
spec=importlib.util.spec_from_file_location('upstream_pack',D/'fm1pkg_make.py')
require(sha((D/'fm1pkg_make.py').read_bytes())=='f602071a0000b698f2dd10550aef37d411ebf90c53a1af324175dc2adb247e2d','unexpected packer')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def unpack(raw):
    require(len(raw)>=1024,'short FWSC')
    product=''.join(chr((raw[i*48+47]-i-1)&255) for i in range(20) if raw[i*48+47]!=0x7d)
    logical=b''.join(raw[i*48:i*48+47] for i in range(20))+raw[960:]
    h=bytearray(logical[:64]);m.enc(h,0,64)
    require(struct.unpack_from('<H',h)[0]==m.crc16(h[2:]),'header CRC')
    length,count=struct.unpack_from('<IH',h,4)
    require(length==len(logical) and count==2 and h[16:22]==b'AC791N','header layout')
    listing=logical[64:224];require(struct.unpack_from('<H',h,2)[0]==m.crc16(listing),'table CRC')
    files={}
    for i in range(count):
        e=bytearray(listing[i*80:(i+1)*80]);m.enc(e,0,80)
        typ,idx,crc,_,off,n,aligned=struct.unpack_from('<HHHHIII',e)
        name=bytes(e[64:80]).split(b'\0')[0].decode('ascii')
        require(idx==i and off>=1024 and off+n<=length and aligned==((n+31)&~31),'file layout')
        data=logical[off:off+n];require(m.crc16(data)==crc,'file CRC')
        files[name]=data
    require(set(files)=={'flash.bin','ota.bin'},'file set')
    return product,files['flash.bin'],files['ota.bin']
def area_of(flash):
    require(len(flash)==m.FLASH_SIZE,'flash size')
    head=bytearray(flash[0x4000:0x4020]);m.sfc(head,0,32,0,m.KEY)
    require(m.crc16(head[2:])==struct.unpack_from('<H',head)[0],'entry CRC')
    n=struct.unpack_from('<I',head,8)[0]
    require(head[16:32].startswith(b'app_area_head\0') and 0x120+m.APP_SLOT<=n<=len(flash)-0x4000,'area layout')
    a=bytearray(flash[0x4000:0x4000+n]);m.sfc(a,0,n,0,m.KEY)
    require(m.crc16(a[32:])==struct.unpack_from('<H',a,2)[0],'area CRC')
    require(m.crc16(a[34:64])==struct.unpack_from('<H',a,32)[0],'app entry CRC')
    require(struct.unpack_from('<II',a,36)==(0x120,m.APP_SLOT),'app layout')
    require(m.crc16(a[0x120:0x120+m.APP_SLOT])==struct.unpack_from('<H',a,34)[0],'app CRC')
    return a
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('bank',type=Path,help='authorized local 416724-byte bank.bin')
    p.add_argument('output',type=Path,help='output FWSC (must not exist)')
    args=p.parse_args()
    require(not args.output.exists(),'output already exists')
    bank=args.bank.read_bytes();require(len(bank)==416724 and sha(bank)==BANK,'wrong reference bank')
    app=(D/'firmware.bin').read_bytes();raw=(D/'firmware.fwsc').read_bytes();placeholder=(D/'placeholder.bin').read_bytes()
    require(sha(app)==APP and sha(raw)==TEMPLATE,'template SHA mismatch')
    require(len(app)==479928 and len(placeholder)==416724 and app.count(placeholder)==1 and app.index(placeholder)==54320,'template layout')
    require(sha(placeholder)=='97a167e6899a35d84175151bf06f8d6d094522b9348f7d7a89e4579af82cdbcd','placeholder SHA mismatch')
    product,flash,ota=unpack(raw);require(product=='FM-1_948' and m.ufw(flash,ota,product)==raw,'template round trip')
    area=area_of(flash)
    require(area[0x120:0x120+m.APP_SLOT]==app+b'\xff'*(m.APP_SLOT-len(app)),'app mismatch')
    new=app[:54320]+bank+app[54320+len(bank):]
    require(len(new)==len(app)<=m.APP_SLOT,'capacity')
    area[0x120:0x120+len(new)]=new
    for at,start,end in [(34,0x120,0x120+m.APP_SLOT),(32,34,64),(2,32,len(area)),(0,2,32)]:
        struct.pack_into('<H',area,at,m.crc16(area[start:end]))
    m.sfc(area,0,len(area),0,m.KEY)
    pkg=m.ufw(flash[:0x4000]+area+flash[0x4000+len(area):],ota,product)
    require(sha(pkg)==FINAL,'output differs from the hardware-tested reference; refusing to write')
    args.output.write_bytes(pkg)
    print('Exact reference FWSC reconstructed:',args.output)
    print('SHA-256:',sha(pkg))
if __name__=='__main__': main()
