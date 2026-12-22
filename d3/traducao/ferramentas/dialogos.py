import struct,glob,os,re
from falas import *
from PIL import Image
n,base,off,ids,S=talk.ler(open('en/talk.dat','rb').read())
# larguras pela tinta de cada letra na fonte do jogo
_ffm=open('en/font.ffm','rb').read()
_r=open('en/font.raw','rb').read()[16:]
_im=Image.frombytes('RGBA',(1024,256),_r[:1024*256*4]).split()[0]
def _glifo(b):
    a=(b[0]-0x81 if b[0]<0xA0 else b[0]-0xC1)*192+b[1]-0x40
    p=206+a*2; return struct.unpack('>H',_ffm[p:p+2])[0] if p+2<=len(_ffm) else 0
_w={}
def larg(b):
    if b==b'\x81\x40': return 8
    if b not in _w:
        g=_glifo(b); x,y=g%36*28,g//36*28
        bb=_im.crop((x,y,x+28,y+28)).getbbox(); _w[b]=(bb[2]-bb[0]+2) if bb and g else 26
    return _w[b]
def px(s): return sum(larg(s[i:i+2]) for i in range(0,len(s),2))
def paginas(t):
    """para cada grupo: (linhas, limite) onde limite respeita 3 linhas por pagina"""
    P=talk.partes(t); g=[];pag=0;pags=[];ant=False
    for k,b in P:
        if k=='t':
            if ant: g[-1][0].append(b)
            else: g.append([[b],pag])
            ant=True
        else:
            ant=False
            if b[0] in (2,3): pag+=1
    tot={}
    for l,p in g: tot[p]=tot.get(p,0)+len(l)
    return [(l,len(l)+max(0,3-tot[p])) for l,p in g]
PG=[paginas(t) for t in S]
UN={}; ORD=[]
for i,g in enumerate(PG):
    for k,(l,lim) in enumerate(g):
        c=tuple(l)
        if c not in UN: UN[c]=len(ORD); ORD.append([c,lim,i])
        else: ORD[UN[c]][1]=min(ORD[UN[c]][1],lim)
def texto(c): return ' '.join(dec(x) for x in c)
def quebrar(t,maxpx,lim,enc):
    if '|' in t: return [enc(x) for x in t.split('|')]
    pal=t.split(' '); W=[px(enc(p)) for p in pal]
    def tenta(L):
        ls=[];cur=[];w=0
        for p,q in zip(pal,W):
            if cur and w+8+q>L: ls.append(' '.join(cur)); cur=[p]; w=q
            else: w+=(8 if cur else 0)+q; cur.append(p)
        ls.append(' '.join(cur)); return ls
    ls=tenta(maxpx); k=len(ls)
    if k>1:                      # equilibra: menor largura com o mesmo numero de linhas
        lo=max(W)
        for L in range(maxpx,int(lo)-1,-8):
            x=tenta(L)
            if len(x)>k: break
            ls=x
    return [enc(x) for x in ls]
MAXPX=max(px(l) for c,_,_ in ORD for l in c if len(l)%2==0)
def traducoes():
    T={}
    for f in sorted(glob.glob('../pt/d_*.txt')):
        for l in open(f,encoding='utf8').read().split('\n'):
            m=re.match(r'(\d+):(.*)',l)
            if m and m[2].strip(): T[int(m[1])]=m[2].strip()
    return T
def montar_dialogos(enc,avisar=True):
    T=traducoes(); out=[]; ruim=0; prim={}
    for i,o in enumerate(off): prim.setdefault(o,i)
    L={}
    for u,t in T.items():
        ls=quebrar(t,MAXPX,ORD[u][1],enc); L[u]=ls
        if len(ls)>ORD[u][1] or max(map(px,ls))>MAXPX:
            ruim+=1
            if avisar and ruim<60: print('EXCEDE',u,len(ls),ORD[u][1],t)
    for i,g in enumerate(PG):
        if prim[off[i]]!=i: continue
        for k,(l,_) in enumerate(g):
            u=UN[tuple(l)]
            if u in L: out.append((i,k,b'\0'.join(L[u])))
    if avisar: print('traduzidas',len(T),'de',len(ORD),'excedem',ruim)
    return out
if __name__=='__main__':
    import collections
    print(len(ORD),MAXPX,collections.Counter(o[1] for o in ORD)); 
    top=sorted(((px(l),dec(l)) for c,_,_ in ORD for l in c),reverse=True)[:8]; print(top)
