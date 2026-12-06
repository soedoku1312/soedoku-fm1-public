#!/usr/bin/env python3
import sys,struct,hashlib,zipfile,json
from pathlib import Path
sys.path.insert(0,'tools')
import fm1pkg_make as P
import fm1_install as I

def unpack(raw):
    z=I.logical_image(raw);h=bytearray(z[:64]);P.enc(h,0,64)
    assert P.crc16(h[2:])==struct.unpack_from('<H',h)[0]
    total,n=struct.unpack_from('<IH',h,4);assert total==len(z) and n==2
    entries=z[64:64+n*80];assert P.crc16(entries)==struct.unpack_from('<H',h,2)[0]
    files={}
    for i in range(n):
        e=bytearray(entries[i*80:(i+1)*80]);P.enc(e,0,80)
        typ,idx,crc,_,off,length,_=struct.unpack_from('<HHHHIII',e)
        assert idx==i and off+length<=len(z)
        data=z[off:off+length];assert P.crc16(data)==crc
        files[typ]=data
    return files
raw=Path('build/tribe.fwsc').read_bytes(); old=Path(sys.argv[1]).read_bytes();f=unpack(raw);o=unpack(old)
app=Path('build/x0x.bin').read_bytes();loader=Path('build/loader/ota.bin').read_bytes();assert f[100]==loader==o[100]; assert f[0][:0x4000]==o[0][:0x4000];assert len(f[0])==P.FLASH_SIZE
# independently decode the SFC app and validate its entry/payload CRCs
area=bytearray(f[0][0x4000:]);P.sfc(area,0,len(area),0,P.KEY)
head=area[:32];assert P.crc16(head[2:])==struct.unpack_from('<H',head)[0]
crc,addr,size=struct.unpack_from('<HII',head,2);assert P.crc16(area[32:size])==crc
entry=area[32:64];assert P.crc16(entry[2:])==struct.unpack_from('<H',entry)[0]
crc,off,size=struct.unpack_from('<HII',entry,2);assert off==0x120 and size==P.APP_SLOT
assert P.crc16(area[off:off+size])==crc
assert area[off:off+len(app)]==app and all(x==255 for x in area[off+len(app):off+size])
print('PASS package headers, both payload CRCs, nested app entry/payload CRCs, exact app match')
print('PASS loader and packaged first 16 KiB identical to reference package; flash image ends at 0x93000')
print('Identity:',I.product_of(raw),'package length:',len(raw),'SHA256:',hashlib.sha256(raw).hexdigest())
