import sys
from dialogos import *
NOME={}
def falantes(t):
    out=[];q=None;ant=False
    for k,b in talk.partes(t):
        if k=='c':
            ant=False
            j=b.rfind(b'\x07\x02\x00\x05')
            if j>=0 and j+6<=len(b): q=b[j+4]|b[j+5]<<8
            else:
                j=b.rfind(b'\x05')
                if j>=0 and j+3<=len(b) and b[j+2]<4: q=b[j+1]|b[j+2]<<8
        else:
            if not ant: out.append(q)
            ant=True
    return out
def fala(a,b,novo=True,visto=None):
    visto=set() if visto is None else visto
    T=traducoes()
    for i in range(a,b):
        cab=False; fa=falantes(S[i]); ult=None
        for (l,_),q in zip(PG[i],fa):
            u=UN[tuple(l)]
            if u in visto or (novo and u in T): continue
            visto.add(u)
            if not cab: print(f'#{i}/{ids[i]}'); cab=True
            print((f'<{NOME.get(q,q)}>' if q!=ult else '')+f'{u}:{texto(ORD[u][0])}'); ult=q
if __name__=='__main__': fala(int(sys.argv[1]),int(sys.argv[2]))
