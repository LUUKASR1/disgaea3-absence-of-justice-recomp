"""Gera ptbr.tsv (indice expandido) a partir dos arquivos pt/, conferindo limites."""
import re,sys,glob,struct
sys.path.insert(0,'/home/claude/d3port/d3/traducao')
from cod import *; from strs import *; import talk
SP={'"':'”',"'":'’','-':'−','~':'〜'}
def enc(s,ascii_tokens=()):
    """texto -> bytes do jogo; %tokens listados em ascii_tokens ficam em ASCII"""
    out=b'';i=0; fila=list(ascii_tokens)
    while i<len(s):
        m=re.match(r'%\d*[a-z]',s[i:])
        if m:
            a=fila.pop(0) if fila else True
            out+=m.group().encode() if a else b''.join(enc1(c) for c in m.group()); i+=m.end(); continue
        out+=enc1(s[i]); i+=1
    return out
def enc1(c):
    o=ord(c)
    if 0xC0<=o<=0xFF: return bytes([0xF0,0x42+o-0xC0])
    if c in '¡¿': return bytes([0xF0,0x40+'¡¿'.index(c)])
    if c==' ': return b'\x81\x40'
    if c in SP: c=SP[c]
    elif 0x21<=o<=0x7E: c=chr(o+0xFEE0)
    return c.encode('cp932')
def raw_tokens(b):
    """para cada %token do original: esta em ASCII?"""
    r=[];p=0
    while p<len(b):
        if b[p]==0x25: r.append(True); p+=1
        elif b[p:p+2]==b'\x81\x93' and re.match(rb'(\x82[\x4f-\x58])*\x82[\x81-\x9a]',b[p+2:]): r.append(False); p+=2
        else: p+=2 if lead(b[p]) else 1
    return r
def carrega(f):
    d={}
    for l in open(f,encoding='utf8').read().split('\n'):
        if l.strip(): i,t=l.split(':',1); d[int(i)]=t
    return d
linhas=[]; erros=[]
def campo(tab_,i,off,cap,t,orig):
    if len(enc(t))//2>cap: erros.append((tab_,i,off,cap,len(enc(t))//2,t))
    linhas.append(f'{tab_}\t{i}\t{off}\t{cap*2}\t{enc(t).hex()}\t{t}')
en=prog(open('en/InProgramTxtDB.dat','rb').read()); fr=prog(open('fr/InProgramTxtDB.dat','rb').read())
P=carrega('pt/prog.txt'); largas=[]
for i,(p,b,z) in enumerate(en):
    e=enc(P[i],raw_tokens(b)); linhas.append(f'prog\t{i}\t0\t0\t{e.hex()}\t{P[i]}')
    mx=max(len(dec(b)),len(dec(fr[i][1])))
    if len(P[i])>mx+max(3,mx*.15): largas.append((i,mx,len(P[i]),dec(b),P[i]))
def tabela(nome,arq,F,igual=False):
    n,rs,R,d=tab(nome); T=carrega(arq); por={}
    for i,r in enumerate(R):
        k=tuple(r[o:].split(b'\0')[0] for o,c in F)
        if i in T: por[k]=T[i].split('|')
        t=por.get(k)
        if not t: continue
        for (o,c),x in zip(F,t):
            if x: campo(nome,i,o,c,x,r)
tabela('charhelp','pt/charhelp.txt',[(0,40),(92,40),(184,42)])
tabela('committee','pt/committee.txt',[(90,54),(200,54),(310,54)])
tabela('ship','pt/ship.txt',[(50,40),(132,40),(214,40)])
tabela('WISH','pt/wish.txt',[(12,31),(76,63)])
G=carrega('pt/ge.txt')
for i,t in G.items():
    a,b=t.split('|'); campo('ge',i,0,14,a,None); campo('ge',i,30,55,b,None)
# professores: mesmas frases do guia de personagens
n,rs,R,d=tab('charhelp'); CH=carrega('pt/charhelp.txt'); mp={}
for i,t in CH.items():
    for o,x in zip((0,92,184),t.split('|')): mp[dec(R[i][o:].split(b'\0')[0])]=x
at=dict(HP='HP',SP='SP',ATK='ATK',DEF='DEF',INT='INT',SPD='SPD',HIT='HIT',RES='RES')
n,rs,R,d=tab('teacher')
for i,r in enumerate(R):
    a=dec(r[52:].split(b'\0')[0]).split()[0]; campo('teacher',i,52,18,'Cresce '+(at.get(a) or 'tudo'),r)
    for o in(92,188):
        k=dec(r[o:].split(b'\0')[0]); campo('teacher',i,o,40,mp[k],r)
    k=dec(r[284:].split(b'\0')[0]).split(); v='Prioriza' if k[0]=='Emphasizes' else 'Força'
    campo('teacher',i,284,46,f"{v} {at.get(k[1],'tudo')} para quem senta na frente.",r)
if __name__=='__main__':
    for e in erros: print('LONGO',e)
    for e in largas: print('larga',e)
    print(len(linhas))
def gravar(saida,D=()):
    b=bytearray(b'D3TR')
    def reg(t,nome,i,off,cap,x): b.extend(t.encode()+bytes([len(nome)])+nome.encode()+struct.pack('>4H',i,off,cap,len(x))+x)
    for l in linhas:
        n,i,o,c,h=l.split('\t')[:5]
        if n=='prog': reg('P','',int(i),0,0,bytes.fromhex(h))
        else: reg('T',n,int(i),int(o),int(c),bytes.fromhex(h))
    for s,g,x in D: reg('D','',s,g,0,x)
    open(saida,'wb').write(b)
if __name__=='__main__':
    D=[]
    try:
        from dialogos import montar_dialogos; D=montar_dialogos(enc)
    except ImportError: pass
    gravar('/home/claude/tr/ptbr.d3t',D); print('falas',len(D))
