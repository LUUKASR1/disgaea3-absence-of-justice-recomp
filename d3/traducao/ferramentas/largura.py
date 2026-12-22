"""Confere a largura em pixels: a frase em portugues nao pode passar da maior entre ingles e frances (as caixas do jogo cabem as duas)."""
import re
from montar import *
from dialogos import px
def w(b):
    # %d, %s etc. ocupam o mesmo nos tres idiomas: valem 40
    b=re.sub(rb'%\d*[a-z]',b'\x82\x4f\x82\x4f\x82\x4f',b); return px(b) if len(b)%2==0 else px(b[:-1])
R=[]
for i,(p,b,z) in enumerate(en):
    pt=enc(P[i],raw_tokens(b)); a,f,t=w(b),w(fr[i][1]),w(pt)
    if t>max(a,f)+1: R.append((t-max(a,f),i,a,f,t,dec(b),dec(fr[i][1]),P[i]))
if __name__=='__main__':
    print(len(R),'de',len(en))
    for r in sorted(R,key=lambda r:r[1]): print(f'{r[1]}\t+{r[0]}\t{r[2]}/{r[3]}/{r[4]}\t{r[5]} | {r[6]} | {r[7]}')
