import sys, json, re
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from text_en import EN
K=[0xfc,0xcf,0xab]
src, dst = sys.argv[1], sys.argv[2]
d=bytearray(open(src,'rb').read())
for i in range(len(d)): d[i]^=K[i%3]
fmt=re.compile(r'%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z%]')
changed=0
for idx,en in EN.items():
    old=bytes(d[idx*300:(idx+1)*300]).split(b'\0')[0].decode('cp1252')
    if fmt.findall(old)!=fmt.findall(en):
        print('FORMAT MISMATCH',idx,repr(old),repr(en)); sys.exit(1)
    b=en.encode('cp1252')
    assert len(b)<300, idx
    d[idx*300:(idx+1)*300]=b+b'\0'*(300-len(b))
    changed+=1
for i in range(len(d)): d[i]^=K[i%3]
open(dst,'wb').write(d)
print('translated',changed)
