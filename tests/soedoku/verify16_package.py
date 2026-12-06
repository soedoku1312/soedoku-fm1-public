#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import sys,struct,hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools'))
import fm1pkg_make as f

def unpack(path):
 raw=Path(path).read_bytes(); logical=b''.join(raw[i*48:i*48+47] for i in range(20))+raw[960:]
 h=bytearray(logical[:64]);f.enc(h,0,64)
 hc,lc,total,n=struct.unpack_from('<HHIH',h)
 assert hc==f.crc16(h[2:]) and total==len(logical) and n==2 and h[16:22]==b'AC791N'
 lst=logical[64:64+n*80];assert f.crc16(lst)==lc
 out={}
 for i in range(n):
  e=bytearray(lst[i*80:(i+1)*80]);f.enc(e,0,80)
  typ,ix,crc,rsv,off,size,pad=struct.unpack_from('<HHHHIII',e)
  d=logical[off:off+size];assert len(d)==size and f.crc16(d)==crc and typ not in out;out[typ]=d
 assert set(out)=={0,100};return out
new=unpack(sys.argv[1]);old=unpack(sys.argv[2]);app=Path(sys.argv[3]).read_bytes();ota=Path(sys.argv[4]).read_bytes()
assert len(new[0])==f.FLASH_SIZE==0x93000 and new[0][:0x4000]==old[0][:0x4000]
assert new[100]==old[100]==ota
region=bytearray(new[0][0x4000:]);f.sfc(region,0,len(region),0,f.KEY)
for off in [0,32,64]:
 assert struct.unpack_from('<H',region,off)[0]==f.crc16(region[off+2:off+32])
acrc,aoff,asize=struct.unpack_from('<HII',region,34)
assert aoff==0x120 and asize==f.APP_SLOT and acrc==f.crc16(region[aoff:aoff+asize])
assert bytes(region[aoff:aoff+len(app)])==app and all(x==255 for x in region[aoff+len(app):aoff+asize])
print('PASS header/list CRC and both payload CRCs; nested app header, app payload CRC and exact compiled app match')
print('PASS OTA loader and packaged first 16 KiB unchanged from supplied baseline; packaged flash ends at 0x93000')
print('SHA256',hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest())
