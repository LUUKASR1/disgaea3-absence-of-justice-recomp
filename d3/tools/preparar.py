#!/usr/bin/env python3
"""Prepara o jogo no PC do jogador: baixa o compilador e o SDK, gera o codigo a partir do disco dele e compila. O launcher chama este
arquivo e le a saida: "@@ porcento etapa detalhe" a cada avanco e "@! codigo detalhe" se algo falhar. O resto vai para o registro.
Nada do jogo e baixado e nada e enviado. Interrompido, continua de onde parou.
Uso: preparar.py <pasta PORT> <EBOOT.elf> [copia do disco: .iso ou pasta com PS3_GAME] [--chave=<.dkey>] [--hd | --so-hd]
Com a copia, a pasta PS3_GAME e extraida antes; a ISO cifrada abre com a chave do proprio disco, dada ou ao lado dela. --hd cria tambem as
imagens em HD (hd.py); --so-hd cria so elas, num jogo ja pronto"""
import ctypes
import hashlib
import json
import os
import re
import shutil
import ssl
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.request
import zipfile
from pathlib import Path

from iso import Iso, IsoInvalida, chaves_perto, ler_chave

FONTE = Path(__file__).resolve().parents[2]            # preparo/fonte, com d3/ e ID
PINOS = json.loads((Path(__file__).parent / "ferramentas.json").read_text())
MB = 1 << 20
PINOS |= json.loads((Path(__file__).parent / "ferramentas_hd.json").read_text())
PINOS |= json.loads((Path(__file__).parent / "ferramentas_disco.json").read_text())
EXTRAS = ("numpy", "pillow", "opencv-python-headless")
WIN = os.name == "nt"
registro = None
inicio, fim = 0.0, 100.0                                 # trecho da barra que a fase atual ocupa

class Falha(Exception):
    def __init__(self, codigo, detalhe=""):
        super().__init__(f"{codigo} {detalhe}")
        self.codigo, self.detalhe = codigo, detalhe

def anotar(*t):
    registro.write(" ".join(map(str, t)) + "\n")
    registro.flush()

def avanco(pct, etapa, detalhe=""):
    print(f"@@ {inicio + pct * (fim - inicio) / 100:.1f} {etapa} {detalhe}", flush=True)

def sha(caminho):
    with open(caminho, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def codigo_do_elf(caminho):
    """so o que o PS3 carrega: ferramentas diferentes mudam cabecalhos do mesmo EBOOT.elf"""
    d = Path(caminho).read_bytes()
    if d[:4] != b"\x7fELF" or d[4] != 2:
        return ""
    be = lambda p, n: int.from_bytes(d[p:p + n], "big")
    h, ini, tam, n = hashlib.sha256(), be(32, 8), be(54, 2), be(56, 2)
    for i in range(n):
        p = ini + i * tam
        if be(p, 4) == 1:
            o, v, z = be(p + 8, 8), be(p + 16, 8), be(p + 32, 8)
            h.update(v.to_bytes(8, "big") + (d[o:o + z] if o else b""))
    return h.hexdigest()

# ---- downloads -----------------------------------------------------------------------------------------------------
def baixar(nome, destino, feito, total, faixa):
    p = PINOS[nome]
    if destino.exists():
        if "sha256" not in p or sha(destino) == p["sha256"]:
            return
        destino.unlink()
    parte = destino.with_name(destino.name + ".part")
    for tentativa in range(5):
        tem = parte.stat().st_size if parte.exists() else 0
        if p.get("tamanho") and tem >= p["tamanho"]:
            tem = 0
        if not p.get("tamanho"):
            tem = 0                                     # sem tamanho conhecido nao da para continuar
        cab = {"User-Agent": "Disgaea3Launcher"}
        if tem:
            cab["Range"] = f"bytes={tem}-"
        try:
            with urllib.request.urlopen(urllib.request.Request(p["url"], headers=cab), timeout=40) as r:
                if tem and r.status != 206:
                    tem = 0
                with open(parte, "ab" if tem else "wb") as f:
                    visto = 0
                    while bloco := r.read(256 * 1024):
                        f.write(bloco)
                        tem += len(bloco)
                        if time.monotonic() - visto > 0.3:
                            visto = time.monotonic()
                            avanco(faixa[0] + (faixa[1] - faixa[0]) * min(1, (feito + tem) / total), "baixar", f"{(feito + tem) // MB} / {total // MB} MB")
            if p.get("tamanho") and tem < p["tamanho"]:
                raise OSError("download incompleto")
            if "sha256" in p and sha(parte) != p["sha256"]:
                parte.unlink()
                raise OSError("conteudo diferente do esperado")
            os.replace(parte, destino)
            anotar("baixado", nome, tem)
            return
        except (OSError, urllib.error.URLError, ssl.SSLError, TimeoutError) as e:
            anotar("download", nome, "tentativa", tentativa + 1, repr(e))
            if getattr(e, "errno", None) == 28:
                raise Falha("espaco")
            time.sleep(2 * tentativa + 1)
    raise Falha("internet", nome)

def abrir(arquivo, destino, usar, raiz=True):
    """extrai para uma pasta temporaria e so entao poe no lugar: uma parada no meio nao deixa ferramenta pela metade"""
    if destino.exists():
        return
    tmp = destino.with_name(destino.name + ".tmp")
    if tmp.exists():
        shutil.rmtree(tmp)
    with zipfile.ZipFile(arquivo) as z:
        for i in z.infolist():
            nome = i.filename.split("/", 1)[1] if raiz else i.filename
            if not nome or nome.endswith("/") or not usar(nome):
                continue
            alvo = (tmp / nome).resolve()
            if not alvo.is_relative_to(tmp.resolve()):
                raise Falha("interno", "caminho invalido no pacote")
            alvo.parent.mkdir(parents=True, exist_ok=True)
            with z.open(i) as a, open(alvo, "wb") as b:
                shutil.copyfileobj(a, b, 1 << 20)
    os.replace(tmp, destino)

# ---- SDK -----------------------------------------------------------------------------------------------------------
def aplicar(diff, raiz):
    """git diff de texto, aplicado sem tolerancia: cada linha de contexto precisa bater"""
    linhas = diff.read_bytes().split(b"\n")
    i, n = 0, len(linhas)
    while i < n:
        if not linhas[i].startswith(b"diff --git "):
            i += 1
            continue
        i += 1
        novo = False
        antes = depois = None
        while i < n and not linhas[i].startswith((b"@@ ", b"diff --git ")):
            novo |= linhas[i].startswith(b"new file")
            if linhas[i].startswith(b"--- "):
                antes = linhas[i][4:].rstrip(b"\t").decode()
            if linhas[i].startswith(b"+++ "):
                depois = linhas[i][4:].rstrip(b"\t").decode()
            i += 1
        if depois is None:
            continue
        alvo = raiz / depois[2:]
        velho = [] if novo or antes == "/dev/null" else alvo.read_bytes().split(b"\n")
        saida, pos = [], 0
        fim_sem_quebra = False
        while i < n and linhas[i].startswith(b"@@ "):
            a, b, c, d = re.match(rb"@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", linhas[i]).groups()
            ini, tira, poe = int(a), int(b or 1), int(d or 1)
            ini = ini - 1 if tira else ini
            if novo:
                ini = 0
            saida += velho[pos:ini]
            pos = ini
            i += 1
            while tira or poe or (i < n and linhas[i].startswith(b"\\")):
                l = linhas[i]
                i += 1
                s, t = l[:1], l[1:]
                if s == b"\\":
                    fim_sem_quebra = ultimo in (b"+", b" ")
                    continue
                if s in (b" ", b""):
                    if velho[pos] != t:
                        raise Falha("interno", f"SDK diferente em {depois}:{pos + 1}")
                    saida.append(t)
                    pos, tira, poe = pos + 1, tira - 1, poe - 1
                elif s == b"-":
                    if velho[pos] != t:
                        raise Falha("interno", f"SDK diferente em {depois}:{pos + 1}")
                    pos, tira = pos + 1, tira - 1
                else:
                    saida.append(t)
                    poe -= 1
                ultimo = s or b" "
        saida += velho[pos:]
        if (novo or pos >= len(velho)) and not fim_sem_quebra:
            saida.append(b"")
        alvo.parent.mkdir(parents=True, exist_ok=True)
        alvo.write_bytes(b"\n".join(saida))

def impressao(raiz):
    h = hashlib.sha256()
    for f in sorted((p for p in raiz.rglob("*") if p.is_file() and "__pycache__" not in p.parts), key=lambda p: p.relative_to(raiz).as_posix()):
        h.update(f.relative_to(raiz).as_posix().encode() + b"\0" + hashlib.sha256(f.read_bytes()).digest())
    return h.hexdigest()

def preparar_sdk(base, zipe):
    sdk, marca, diff = base / "ps3recomp", base / "ps3recomp.ok", FONTE / "d3/sdk-disgaea3.diff"
    quero = sha(diff)
    if sdk.exists() and marca.exists() and marca.read_text() == quero:
        return
    novo = base / "ps3recomp.novo"
    if novo.exists():
        shutil.rmtree(novo)
    abrir(zipe, novo, lambda nome: True)
    aplicar(diff, novo)
    if impressao(novo) != PINOS["sdk"]["resultado"]:
        shutil.rmtree(novo)
        zipe.unlink()
        raise Falha("sdk")
    if sdk.exists():                                         # o que nao mudou guarda a data, para nao recompilar o jogo inteiro
        for f in novo.rglob("*"):
            v = sdk / f.relative_to(novo)
            if f.is_file() and v.is_file() and v.stat().st_size == f.stat().st_size and v.read_bytes() == f.read_bytes():
                os.utime(f, ns=(v.stat().st_atime_ns, v.stat().st_mtime_ns))
        shutil.rmtree(sdk)
    novo.rename(sdk)
    marca.write_text(quero)

# ---- execucao ------------------------------------------------------------------------------------------------------
def rodar(cmd, cwd, env, linha=None, limite=None):
    anotar(">", " ".join(map(str, cmd)))
    p = subprocess.Popen(list(map(str, cmd)), cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, encoding="utf-8", errors="replace")
    relogio = threading.Timer(limite, p.kill) if limite else None
    if relogio:
        relogio.start()
    for l in p.stdout:
        registro.write(l)
        if linha:
            linha(l)
    registro.flush()
    if relogio:
        relogio.cancel()
    return p.wait()

def nucleos():
    """arquivos de codigo gerado pedem ate ~2 GB cada um para compilar"""
    n = os.cpu_count() or 2
    if WIN:
        class M(ctypes.Structure):
            _fields_ = [("n", ctypes.c_ulong), ("carga", ctypes.c_ulong)] + [(c, ctypes.c_ulonglong) for c in "abcdefg"]
        m = M(n=ctypes.sizeof(M))
        if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m)):
            n = min(n, max(1, int(m.a / (1 << 30) / 2)))
    return max(1, n)

def pasta_de_trabalho(port):
    """o compilador nao lida bem com acentos nem com caminhos muito longos"""
    serve = lambda p: str(p).isascii() and len(str(p)) < 110
    for p in (port / "preparo", Path(os.environ.get("LOCALAPPDATA", "")) / "Disgaea3-preparo", Path(os.environ.get("SystemDrive", "C:") + "\\") / "Disgaea3-preparo"):
        if serve(p) and p.is_absolute():
            try:
                p.mkdir(parents=True, exist_ok=True)
                return p
            except OSError:
                pass
    raise Falha("pasta")

def espelhar(de, para):
    """copia so o que mudou: o compilador reaproveita o resto"""
    tem = set()
    for f in de.rglob("*"):
        if f.is_file() and "__pycache__" not in f.parts:
            r = f.relative_to(de)
            tem.add(r)
            alvo = para / r
            if not alvo.exists() or alvo.read_bytes() != f.read_bytes():
                alvo.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(f, alvo)
    for f in list(para.rglob("*")):
        if f.is_file() and f.relative_to(para) not in tem:
            f.unlink()

def trocar(novo, destino):
    tmp = destino.with_name(destino.name + ".novo")
    shutil.copyfile(novo, tmp)
    for _ in range(10):
        try:
            os.replace(tmp, destino)
            return
        except PermissionError:
            time.sleep(0.5)
    raise Falha("aberto", destino.name)

def ligar(de, para):
    """sem gastar espaco quando as duas pastas estao no mesmo disco"""
    para.parent.mkdir(parents=True, exist_ok=True)
    try:
        os.link(de, para)
    except OSError:
        tmp = para.with_name(para.name + ".parte")
        shutil.copyfile(de, tmp)
        os.replace(tmp, para)

def da_pasta(origem, usrdir):
    """o jogo ja extraido em outro lugar. A pasta da pessoa fica como esta: aqui so entram ligacoes ou copias"""
    fonte = next((p for p in (origem / "PS3_GAME", origem, origem.parent) if (p / "USRDIR").is_dir()), None)
    if not fonte:
        raise Falha("disco", "PS3_GAME")
    arqs = [f for f in fonte.rglob("*") if f.is_file()]
    faltam = [f for f in arqs if not (a := usrdir.parent / f.relative_to(fonte)).exists() or a.stat().st_size != f.stat().st_size]
    if fonte.stat().st_dev != usrdir.parent.parent.stat().st_dev and shutil.disk_usage(usrdir.parent.parent).free < sum(f.stat().st_size for f in faltam) + (1 << 28):
        raise Falha("espaco", f"{(sum(f.stat().st_size for f in faltam) >> 30) + 1} GB")
    for i, f in enumerate(faltam):
        alvo = usrdir.parent / f.relative_to(fonte)
        if alvo.exists():
            alvo.unlink()
        ligar(f, alvo)
        avanco(20 * (i + 1) / len(faltam), "copiar", f"{i + 1} / {len(faltam)}")

def da_iso(arquivo, usrdir, chave=None):
    """extrai PS3_GAME ao lado do launcher"""
    jogo, parte = usrdir.parent, usrdir.parent.with_name("PS3_GAME.parte")
    if not (usrdir / "Data").is_dir() or parte.exists():   # parte: uma extracao que foi cortada antes de terminar
        avanco(0, "iso")
        try:
            with Iso(arquivo) as iso:
                arqs = iso.jogo()
                anotar("ISO", arquivo, iso.tamanho, len(arqs), "arquivos")
                if iso.cifrada(arqs):
                    chaves = [c for k in ([chave] if chave else []) + chaves_perto(arquivo) if (c := ler_chave(k))]
                    if not any(iso.usar_chave(c, arqs) for c in chaves):
                        raise Falha("chave" if chave else "isocifrada")
                    anotar("ISO cifrada: aberta com a chave do disco")      # a chave nunca vai para o registro
                sfo = next((iso.comeco(p) for n, p in arqs.items() if n.upper() == "PARAM.SFO"), b"")
                if not any(t in sfo for t in (b"BLES00452", b"BLUS30181")):
                    raise Falha("isoversao")
                tem = sum(f.stat().st_size for f in parte.rglob("*") if f.is_file()) if parte.exists() else 0
                gb = max(0, sum(n for p in arqs.values() for _, n in p) - tem) / (1 << 30) + 0.2
                if shutil.disk_usage(jogo.parent).free < gb * (1 << 30):
                    raise Falha("espaco", f"{gb:.0f} GB")
                visto = [0.0]
                def aviso(feito, total):
                    if time.monotonic() - visto[0] > 0.3 or feito == total:
                        visto[0] = time.monotonic()
                        avanco(20 * feito / total, "iso", f"{feito // MB} / {total // MB} MB")
                iso.extrair(arqs, parte, aviso)
        except IsoInvalida as e:
            anotar("ISO", repr(e))
            raise Falha("iso")
        for f in [f for f in parte.rglob("*") if f.is_file()]:      # uma pasta PS3_GAME que ja exista fica com o que tem
            alvo = jogo / f.relative_to(parte)
            if not alvo.exists():
                alvo.parent.mkdir(parents=True, exist_ok=True)
                os.replace(f, alvo)
        shutil.rmtree(parte)
    for nome, _ in PROGRAMAS:                            # quem ja tem os arquivos abertos pode deixa-los ao lado da ISO
        for perto in (arquivo.parent, jogo.parent):
            if not (usrdir / nome).exists() and (perto / nome).is_file():
                shutil.copyfile(perto / nome, usrdir / nome)

# os dois programas do jogo que o disco traz protegidos, e o nome deles la
PROGRAMAS = (("EBOOT.elf", "EBOOT.BIN"), ("NisGraphics.spu.elf", "NisGraphics.spu.self"))

def abrir_programas(port, usrdir):
    """EBOOT.BIN -> EBOOT.elf e NisGraphics.spu.self -> NisGraphics.spu.elf. Quem abre e o RPCS3 oficial, baixado so para isto e apagado em
    seguida (rpcs3 --decrypt). Nenhuma chave passa por aqui, e um EBOOT que nao seja o esperado nao entra na pasta do jogo"""
    global inicio
    falta = [(n, usrdir / o) for n, o in PROGRAMAS if not (usrdir / n).is_file()]
    if not falta:
        return
    sem = [o.name for _, o in falta if not o.is_file()]
    if sem:
        raise Falha("disco", ", ".join(sem))
    base = pasta_de_trabalho(port)
    dl, ajuda, mesa = base / "downloads", base / "ferramentas/rpcs3", base / "abrir"
    dl.mkdir(exist_ok=True)
    ajuda.parent.mkdir(exist_ok=True)
    shutil.rmtree(mesa, ignore_errors=True)
    mesa.mkdir()
    def comeca(p, n):
        if not p.is_file():
            return b""
        with open(p, "rb") as f:
            return f.read(n)
    cifrados = []
    for nome, origem in falta:
        shutil.copyfile(origem, mesa / (nome if comeca(origem, 4) == b"\x7fELF" else origem.name))      # algumas copias ja trazem o programa aberto
        if not (mesa / nome).exists():
            cifrados.append(origem.name)
    rc = 0
    if cifrados:
        avanco(0, "abrir")
        total = PINOS["rpcs3"]["tamanho"] + PINOS["7zr"]["tamanho"]
        if not ajuda.exists():
            baixar("7zr", dl / "7zr.exe", 0, total, (0, 4))
            baixar("rpcs3", dl / "rpcs3.7z", PINOS["7zr"]["tamanho"], total, (0, 4))
            avanco(4, "abrir")
            tmp = ajuda.with_name("rpcs3.tmp")
            shutil.rmtree(tmp, ignore_errors=True)
            if rodar([dl / "7zr.exe", "x", dl / "rpcs3.7z", "-o" + str(tmp), "-y"], base, dict(os.environ), limite=600):
                raise Falha("abrir", "7zr")
            os.replace(tmp, ajuda)
        avanco(5, "abrir")
        (ajuda / "log").mkdir(exist_ok=True)             # sem janela, ele abre o registro antes de criar as proprias pastas
        rc = rodar([ajuda / "rpcs3.exe", *(a for n in cifrados for a in ("--decrypt", mesa / n))], ajuda, dict(os.environ), limite=300)
    ruins = [n for n, _ in falta if comeca(mesa / n, 5) != b"\x7fELF" + (b"\2" if n == "EBOOT.elf" else b"\1")]
    if ruins:
        anotar("abrir programas: saida", f"{rc & 0xFFFFFFFF:#x}", "faltou", ruins)
        raise Falha("abrir", ", ".join(ruins))
    if (mesa / "EBOOT.elf").exists() and codigo_do_elf(mesa / "EBOOT.elf") not in [PINOS["jogo"]["carregado" + d] for d in DISCOS]:
        raise Falha("versao")
    for nome, _ in falta:
        trocar(mesa / nome, usrdir / nome)
    for p in (mesa, ajuda):
        shutil.rmtree(p, ignore_errors=True)
    for n in ("rpcs3.7z", "7zr.exe"):
        (dl / n).unlink(missing_ok=True)
    inicio += 5 * (fim - inicio) / 100

# cada disco: final do nome dos arquivos de dados, versao da atualizacao, ponto de entrada do EBOOT.elf dela e como ela aparece em ferramentas.json.
# "" e "300" sao as pastas e marcas da europeia desde a 1.1.0; a americana usa "usa" e "usa230".
DISCOS = {"": ("_en", "300", 0x2A0528), "usa": ("", "230", 0x2B0510)}

def atualizacao(port, disco):
    """pasta "atualizacao" ao lado do launcher -> {nome: arquivo} da atualizacao deste disco, ou None. Aceita qualquer nome que comece igual, como o jogo"""
    lingua, versao, entrada = DISCOS[disco]
    pedidos = {f"START{lingua}": b"NISPACK\0", f"ANM{lingua}": b"NISPACK\0", f"BG{lingua}": b"NISPACK\0", "BU": b"NISPACK\0", **{f"SndPak_{n}": b"" for n in range(3, 11)}}
    arqs = [p for p in (port / "atualizacao").rglob("*") if p.is_file()]
    def comeca(p, n=32):
        with open(p, "rb") as f:
            return f.read(n)
    elf = next((p for p in arqs if p.name.lower().startswith("eboot") and comeca(p)[:4] == b"\x7fELF" and int.from_bytes(comeca(p)[24:32], "big") == entrada), None)
    if not elf:
        return None
    achados = {"EBOOT": elf}
    for nome, magia in pedidos.items():
        outra = r"(?!_(en|fr)[._])" if not lingua and nome[:3] in ("STA", "ANM") else ""        # textos da europeia nao servem na americana
        bons = [p for p in arqs if re.match(re.escape(nome) + outra + r"[._ (]", p.name, re.I) and comeca(p).startswith(magia) and comeca(p)[:4] != b"NPD\0"]
        if bons:
            achados[nome] = bons[0]
    falta = [n for n in pedidos if n not in achados]
    if falta:
        raise Falha("atualizacao", ", ".join(falta))
    if codigo_do_elf(elf) != PINOS["jogo"]["carregado" + (disco + versao)]:
        raise Falha("versao300")
    return achados

def criar_hd(port, usrdir, base, ferr, env):
    def linha(l):
        m = re.match(r"HD ([\d.]+)", l)
        if m:
            avanco(float(m[1]), "hd")
    avanco(0, "hd")
    if rodar([sys.executable, base / "hd.py", usrdir / "Data", port / "texturas", base / "hd", ferr / "ampliador/realesrgan-ncnn-vulkan.exe"], base, env, linha):
        anotar("imagens em HD: nao foi possivel; o jogo segue com as originais")
        print("@! hd", flush=True)

def principal(port, elf, iso, hd, so_hd, chave=None):
    global inicio, fim
    usrdir = elf.parent
    hd = hd and any(not (port / "texturas" / (n + ".d3p")).exists() for n in ("retratos", "hud", "bustos"))
    if so_hd and not hd:
        return
    if iso:
        da_pasta(iso, usrdir) if iso.is_dir() else da_iso(iso, usrdir, chave)
        inicio = 20.0
    if not so_hd:
        abrir_programas(port, usrdir)
    for f in (elf, usrdir / "NisGraphics.spu.elf"):
        if not f.is_file():
            raise Falha("disco", f.name)
    codigo = codigo_do_elf(elf)
    disco = next((d for d in DISCOS if codigo == PINOS["jogo"]["carregado" + d]), None)
    if disco is None:
        raise Falha("versao")
    lingua = DISCOS[disco][0]
    novo = None if so_hd else atualizacao(port, disco)
    v = disco + (DISCOS[disco][1] if novo else "")
    if hd:
        fim = 15.0 if so_hd else 75.0
    avanco(0, "conferir")
    base = pasta_de_trabalho(port)
    anotar("pasta de trabalho", base, "|", os.cpu_count(), "nucleos, usando", nucleos())
    ferr, dl = base / "ferramentas", base / "downloads"
    ferr.mkdir(exist_ok=True)
    dl.mkdir(exist_ok=True)
    falta = 5 if not (base / ("build" + v)).exists() and not so_hd else 1
    if shutil.disk_usage(base).free < falta << 30:
        raise Falha("espaco", f"{falta} GB")

    # 1. ferramentas
    imagens = all((usrdir / "Data" / a).exists() for a in (("ANM_en.dat", "ANM_fr.dat", "BG_en.dat", "BG_fr.dat") if lingua else ("ANM.dat", "BG.dat")))
    fora = lambda nome: not re.match(r"(i686|armv7|arm64ec|aarch64)-|python/|busybox/|bin/(i686|armv7|arm64ec|aarch64)-", nome)
    lista = [("compilador", ferr / "llvm-mingw", fora, True), ("cmake", ferr / "cmake", lambda n: n.startswith("cmake/data/"), False),
             ("ninja", ferr / "ninja", lambda n: n.endswith("ninja.exe"), False)]
    if so_hd:
        lista = []
    if hd:
        lista.append(("ampliador", ferr / "ampliador", lambda n: n in ("realesrgan-ncnn-vulkan.exe", "vcomp140.dll") or n.startswith("models/realesrgan-x4plus-anime."), False))
    if imagens or hd:
        lista += [(n, ferr / "py" / f"{n}-{PINOS[n]['sha256'][:8]}", lambda n: True, False) for n in EXTRAS]
    (ferr / "py").mkdir(exist_ok=True)
    precisa = [(n, dl / (n + ".zip")) for n, d, _, _ in lista if not d.exists()]
    if not so_hd and (not (base / "ps3recomp.ok").exists() or (base / "ps3recomp.ok").read_text() != sha(FONTE / "d3/sdk-disgaea3.diff")):
        precisa.append(("sdk", dl / "sdk.zip"))
    total = sum(PINOS[n].get("tamanho", 6 * MB) for n, _ in precisa) or 1
    feito = 0
    for n, z in precisa:
        baixar(n, z, feito, total, (1, 18))
        feito += PINOS[n].get("tamanho", 6 * MB)
    for k, (n, d, usar, raiz) in enumerate(lista):
        avanco(18 + 4 * k / len(lista), "extrair")
        abrir(dl / (n + ".zip"), d, usar, raiz)
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("PYTHON")}
    env["PYTHONUTF8"] = "1"
    com_extras = dict(env, PYTHONPATH=os.pathsep.join(str(d) for n, d, _, _ in lista if n in EXTRAS))
    if hd:
        shutil.copyfile(FONTE / "d3/tools/hd.py", base / "hd.py")
        shutil.copyfile(FONTE / "d3/traducao/nis.py", base / "nis.py")
    if so_hd:
        for z in dl.glob("*.zip"):
            z.unlink()
        inicio, fim = fim, 100.0
        return criar_hd(port, usrdir, base, ferr, com_extras)
    avanco(22, "sdk")
    preparar_sdk(base, dl / "sdk.zip")
    for z in dl.glob("*.zip"):
        z.unlink()

    achar = lambda raiz, nome: next(p for p in raiz.rglob(nome))
    bin_ = ferr / "llvm-mingw/bin"
    cmake, ninja = achar(ferr / "cmake", "cmake.exe"), achar(ferr / "ninja", "ninja.exe")
    env["PATH"] = os.pathsep.join([str(bin_), str(ninja.parent), env.get("PATH", "")])

    # 2. codigo do jogo
    espelhar(FONTE / "d3", base / "d3")
    marca, gen = base / f"gen{v}.ok", base / f"gen{v}"
    quero = hashlib.sha256(b"".join((base / "d3/tools" / f).read_bytes() for f in ("gerar_codigo.py", "corrigir_lift.py", "../src/d3_versoes.h")) + (base / "ps3recomp.ok").read_bytes()).hexdigest()
    if not (gen.exists() and marca.exists() and marca.read_text() == quero):
        avanco(24, "gerar")
        feito = base / (gen.name + "-novo")
        if feito.exists():
            shutil.rmtree(feito)
        def linha(l):
            m = re.search(r"\((\d+)%\)", l)
            if m:
                avanco(24 + 6 * int(m[1]) / 100, "gerar")
        if rodar([sys.executable, base / "d3/tools/gerar_codigo.py", novo["EBOOT"].parent if novo else usrdir, feito], base, env, linha):
            raise Falha("gerar")
        espelhar(feito, gen)                            # o que saiu igual fica com a data antiga e nao e compilado de novo
        shutil.rmtree(feito)
        marca.write_text(quero)

    # 3. compilar
    avanco(31, "configurar")
    build = base / ("build" + v)
    barra = lambda p: str(p).replace("\\", "/")
    cache = build / "CMakeCache.txt"
    if cache.exists() and ("CMAKE_HOME_DIRECTORY:INTERNAL=" + barra(base / "d3")).lower() not in cache.read_text(errors="replace").lower():
        anotar("a pasta mudou de lugar: compila do zero")
        shutil.rmtree(build)
    flags = "-D_WIN32_WINNT=0x0A00 -fms-extensions"
    if rodar([cmake, "-S", barra(base / "d3"), "-B", barra(build), "-DGEN_DIR=" + barra(gen), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_SYSTEM_NAME=Windows",
              "-DCMAKE_MAKE_PROGRAM=" + barra(ninja), "-DPython3_EXECUTABLE=" + barra(sys.executable),
              "-DCMAKE_C_COMPILER=" + barra(bin_ / "x86_64-w64-mingw32-clang.exe"), "-DCMAKE_CXX_COMPILER=" + barra(bin_ / "x86_64-w64-mingw32-clang++.exe"),
              "-DCMAKE_RC_COMPILER=" + barra(bin_ / "x86_64-w64-mingw32-windres.exe"), "-DCMAKE_C_FLAGS=" + flags, "-DCMAKE_CXX_FLAGS=" + flags,
              "-DCMAKE_EXE_LINKER_FLAGS=-static -ldxguid -ld3d12 -ldxgi -ld3dcompiler -luuid -lpthread -lxinput9_1_0"], base, env):
        raise Falha("compilar", "cmake")
    ultimo = [0.0]
    def linha(l):
        m = re.match(r"\[(\d+)/(\d+)\]", l)
        if m and time.monotonic() - ultimo[0] > 0.2:
            ultimo[0] = time.monotonic()
            avanco(32 + 62 * int(m[1]) / int(m[2]), "compilar", f"{m[1]} / {m[2]}")
    avanco(32, "compilar")
    j = nucleos()
    while rodar([cmake, "--build", build, "--target", "Disgaea3Recomp", "--parallel", j], base, env, linha):
        if j == 1:
            raise Falha("compilar")
        j = max(1, j // 3)                              # faltou memoria? tenta com menos arquivos de cada vez
        anotar("nova tentativa com", j)
    exe = build / "Disgaea3Recomp.exe"
    pronto = build / "pronto.exe"
    if rodar([bin_ / "llvm-strip.exe", "-o", pronto, exe], base, env):
        raise Falha("compilar", "strip")

    avanco(94, "instalar")
    trocar(pronto, port / "Disgaea3Recomp.exe")
    (port / "preparo").mkdir(exist_ok=True)
    (port / "preparo/pronto.txt").write_text((FONTE / "ID").read_text().strip() + (" " + v if v else ""))

    # 4. narracao, quadrinhos e titulos em portugues: um extra, nunca impede o jogo
    ferramentas = base / "d3/traducao/ferramentas"
    quero = hashlib.sha256((ferramentas / "imagens.py").read_bytes() + (base / "d3/traducao/pt/imagens.txt").read_bytes()).hexdigest()
    def desenhar(dados, nome, marca):
        alvo = port / "traducao" / (nome + "_imagens.d3i")
        if not imagens or alvo.exists() and (not marca.exists() or marca.read_text() == quero):
            return alvo
        avanco(95, "imagens")
        feito = base / (nome + "_imagens.d3i")
        if rodar([sys.executable, ferramentas / "imagens.py", dados, feito], base, com_extras, limite=600) == 0:
            alvo.parent.mkdir(exist_ok=True)
            trocar(feito, alvo)
            marca.write_text(quero)
        else:
            anotar("imagens em portugues: nao foi possivel; o jogo segue com as originais")
        return alvo
    if disco == "usa" and novo:                         # so tem um idioma: desenha direto nos arquivos da atualizacao
        desenhar(f"{novo['ANM']}|{novo['BG']}", "ptbrusa230", base / "imagensusa230.ok")
    elif disco == "usa":
        desenhar(usrdir / "Data", "ptbrusa", base / "imagensusa.ok")
    else:
        alvo = desenhar(usrdir / "Data", "ptbr", base / "imagens.ok")
        if novo and alvo.exists():                      # a 3.00 tem os mesmos desenhos em outras posicoes
            levado = base / "ptbr300_imagens.d3i"
            if rodar([sys.executable, ferramentas / "imagens300.py", usrdir / "Data", novo["ANM_en"], novo["BG_en"], alvo, levado], base, env, limite=600) == 0:
                trocar(levado, port / "traducao/ptbr300_imagens.d3i")
            else:
                anotar("imagens em portugues na 3.00: nao foi possivel")
    if hd:
        inicio, fim = fim, 100.0
        criar_hd(port, usrdir, base, ferr, com_extras)
    avanco(100, "pronto")

if __name__ == "__main__":
    opcoes = [a for a in sys.argv[1:] if a.startswith("--")]
    port, elf, *isos = [Path(os.path.abspath(a)) for a in sys.argv[1:] if not a.startswith("--")]
    logs = Path(os.environ.get("RECOMPLAUNCHER_DATA") or port / "dados") / "logs"
    logs.mkdir(parents=True, exist_ok=True)
    if WIN:
        ctypes.windll.kernel32.SetErrorMode(0x8003)      # um programa que quebra termina, sem janela esperando um clique
    registro = open(logs / time.strftime("preparo-%Y%m%d-%H%M%S.log"), "w", encoding="utf-8")
    try:
        chave = next((Path(o[8:]) for o in opcoes if o.startswith("--chave=")), None)
        principal(port, elf, isos[0] if isos else None, "--hd" in opcoes or "--so-hd" in opcoes, "--so-hd" in opcoes, chave)
    except Falha as e:
        anotar("FALHA", e)
        print("@!", e.codigo, e.detalhe, flush=True)
        sys.exit(1)
    except Exception as e:
        import traceback
        anotar(traceback.format_exc())
        cheio = isinstance(e, OSError) and e.errno == 28
        print("@!", "espaco" if cheio else "interno", "" if cheio else f"{type(e).__name__}: {e}".replace("\n", " ")[:160], flush=True)
        sys.exit(1)
