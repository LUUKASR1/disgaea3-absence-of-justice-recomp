import sys; sys.path.insert(0,'..')
import talk; from cod import dec
def grupos(t):
    """[[linhas...]] : linhas de texto vizinhas, separadas por qualquer comando"""
    g=[];ant=False
    for k,b in talk.partes(t):
        if k=='t':
            if ant: g[-1].append(b)
            else: g.append([b])
            ant=True
        else: ant=False
    return g
