import struct,sys,collections
sys.path.insert(0,'..'); from talk import lead
def runs(r):
    """strings SJIS (>=1 car.) terminadas em 0 no registro: (inicio, bytes)"""
    p=0; out=[]
    while p<len(r)-1:
        if r[p] in range(0x81,0x85) or r[p]==0xf0:
            q=p
            while q+1<len(r) and (lead(r[q])) and r[q+1]>=0x40: q+=2
            if q-p>=2 and (q>=len(r) or r[q]==0): out.append((p,r[p:q])); p=q; continue
        p+=1
    return out
def tab(nm,l='en'):
    d=open(f'{l}/{nm}.dat','rb').read(); n=struct.unpack('>I',d[:4])[0]
    if nm=='ge': n=struct.unpack('>I',d[:4])[0]&0xffff or 64
    rs=(len(d)-8)//n
    return n,rs,[d[8+i*rs:8+(i+1)*rs] for i in range(n)],d
