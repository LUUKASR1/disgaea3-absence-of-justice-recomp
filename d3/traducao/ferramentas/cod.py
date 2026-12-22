import unicodedata
def dec(b):
    out='';p=0
    while p<len(b):
        if b[p]==0xF0 and p+1<len(b): out+=chr(0xC0+b[p+1]-0x42) if b[p+1]>=0x42 else '¡¿'[b[p+1]-0x40]; p+=2; continue
        n=2 if (0x81<=b[p]<=0x9f or 0xe0<=b[p]<=0xfc) else 1
        c=b[p:p+n].decode('cp932','replace'); p+=n
        o=ord(c[0])
        if 0xFF01<=o<=0xFF5E: c=chr(o-0xFEE0)
        elif o==0x3000: c=' '
        out+=c
    return out.replace('’',"'").replace('”','"')
def prog(d):
    p=8;out=[]
    while p<len(d):
        q=p
        while q+1<len(d) and d[q]: q+=2 if (0x81<=d[q]<=0x9f or 0xe0<=d[q]<=0xfc) else 1
        out.append((p,d[p:q])); p=q
        while p<len(d) and d[p]==0: p+=1
        out[-1]+= (p-q,)
    return out
