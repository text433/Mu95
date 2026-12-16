import sys
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dialog_en import DLG
K=[0xfc,0xcf,0xab]
d=bytearray(open(sys.argv[1],'rb').read())
for r,(text,ans) in DLG.items():
    base=r*0x400
    rec=bytearray(d[base:base+0x400])
    for i in range(len(rec)): rec[i]^=K[i%3]
    na=int.from_bytes(rec[0x12C:0x130],'little')
    assert na==len(ans),(r,na,len(ans))
    t=text.encode('cp1252'); assert len(t)<300,(r,len(t))
    rec[0:300]=t+b'\0'*(300-len(t))
    for j,a in enumerate(ans):
        b=a.encode('cp1252'); assert len(b)<64
        rec[0x180+j*64:0x180+(j+1)*64]=b+b'\0'*(64-len(b))
    for i in range(len(rec)): rec[i]^=K[i%3]
    d[base:base+0x400]=rec
open(sys.argv[2],'wb').write(d)
print('dialogs',len(DLG))
