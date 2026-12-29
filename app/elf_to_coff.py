"""Small ELF64 relocatable -> AMD64 COFF converter for freestanding GCC output.
Supports the limited relocation set emitted by this project's build flags.
"""
import struct as s, sys
from pathlib import Path
data=Path(sys.argv[1]).read_bytes()
assert data[:6]==b'\x7fELF\x02\x01'
eh=s.unpack_from('<16sHHIQQQIHHHHHH',data)
shoff,shsize,shnum,shstr=eh[6],eh[11],eh[12],eh[13]
sections=[s.unpack_from('<IIQQQQIIQQ',data,shoff+i*shsize) for i in range(shnum)]
def bytesof(sec): return data[sec[4]:sec[4]+sec[5]]
def string(table,i): return table[i:table.index(b'\0',i)].decode()
names=[string(bytesof(sections[shstr]),q[0]) for q in sections]
idxs=[i for i,q in enumerate(sections) if q[2]&2 and q[1] in (1,8) and q[5]>0]
secmap={i:n+1 for n,i in enumerate(idxs)}
symsec=next(q for q in sections if q[1]==2)
symstrings=bytesof(sections[symsec[6]])
syms=list(s.iter_unpack('<IBBHQQ',bytesof(symsec)))
strs=bytearray(); symtab=bytearray(); symmap={}
def namefield(n):
 b=n.encode()
 if len(b)<=8:return b.ljust(8,b'\0')
 off=len(strs)+4;strs.extend(b+b'\0');return s.pack('<II',0,off)
for i,(no,inf,other,sec,value,size) in enumerate(syms):
 if i==0 or (inf&15)==4:continue
 if sec not in secmap and sec not in (0,0xfff1):continue
 n=string(symstrings,no) if no else names[sec]
 symmap[i]=len(symtab)//18
 symtab.extend(namefield(n)+s.pack('<IhHBB',value,secmap.get(sec,-1 if sec==0xfff1 else 0),0x20 if inf&15==2 else 0,2 if inf>>4 else 3,0))
body=bytearray(); headers=[]
base=20+40*len(idxs)
for secid in idxs:
 q=sections[secid]; n=names[secid]; raw=bytearray(bytesof(q) if q[1]!=8 else b'\0'*q[5]); rel=bytearray()
 for r in sections:
  if r[1]!=4 or r[7]!=secid:continue
  for off,info,add in s.iter_unpack('<QQq',bytesof(r)):
   typ,sym=info&0xffffffff,info>>32
   if typ in (2,4): ct,fmt,val=4,'<i',add+4
   elif typ==1: ct,fmt,val=1,'<q',add
   elif typ in (10,11):ct,fmt,val=2,'<i',add
   else:raise ValueError(f'Unsupported relocation {typ}')
   s.pack_into(fmt,raw,off,val)
   rel.extend(s.pack('<IIH',off,symmap[sym],ct))
 ptr=base+len(body); body.extend(raw); rp=base+len(body); body.extend(rel)
 align=max(1,q[8]); al=(min(align,8192).bit_length())<<20
 flags=(0x60000020 if q[2]&4 else (0xc0000040 if q[2]&1 else 0x40000040))|al
 # Use initialized zero bytes for BSS; simpler portable linking.
 cn=('.bss' if q[1]==8 else n)
 if len(cn)>8:cn=cn[:8]
 headers.append(s.pack('<8sIIIIIIHHI',cn.encode(),0,0,len(raw),ptr,rp if rel else 0,0,len(rel)//10,0,flags))
symptr=base+len(body)
outfile=s.pack('<HHIIIHH',0x8664,len(idxs),0,symptr,len(symtab)//18,0,0)+b''.join(headers)+body+symtab+s.pack('<I',4+len(strs))+strs
Path(sys.argv[2]).write_bytes(outfile)
