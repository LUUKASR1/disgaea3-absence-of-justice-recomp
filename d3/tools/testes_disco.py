#!/usr/bin/env python3
"""Testes da leitura do disco, com uma ISO inventada e cifrada como um disco de PS3. Nada do jogo entra aqui.
Uso: python3 d3/tools/testes_disco.py (precisa do pycryptodome). Com uma pasta, so cria os arquivos de exemplo nela"""
import io
import os
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import iso as I
import preparar as P

S = 2048
CHAVE = bytes(range(16))

def elf(bits, entrada, seg, base=0x10000):
    if bits == 64:
        eh = b"\x7fELF" + bytes([2, 2, 1, 0x66]) + bytes(8) + struct.pack(">HHIQQQIHHHHHH", 2, 21, 1, entrada, 64, 0, 0, 64, 56, 1, 64, 0, 0)
        ph = struct.pack(">IIQQQQQQ", 1, 5, 0x1000, base, base, len(seg), len(seg), 0x1000)
    else:
        eh = b"\x7fELF" + bytes([1, 2, 1, 0]) + bytes(8) + struct.pack(">HHIIIIIHHHHHH", 2, 23, 1, entrada, 52, 0, 0, 52, 32, 1, 40, 0, 0)
        ph = struct.pack(">IIIIIIII", 1, 0x1000, 0, 0, len(seg), len(seg), 5, 128)
    return (eh + ph).ljust(0x1000, b"\0") + seg

def self_de_teste(e):
    """SELF de depuracao, sem cifra: o RPCS3 devolve o ELF que esta dentro"""
    b64 = e[4] == 2
    n_eh, n_ph, H = (64, 56, 0x1000) if b64 else (52, 32, 0x1000)
    pid, ehdr, phdr, segx, ver, sup = 0x70, 0x90, 0xD0, 0x110, 0x130, 0x140
    o = b"SCE\0" + struct.pack(">IHHIQQ", 2, 0x8000, 1, 0, H, len(e)) + struct.pack(">10Q", 3, pid, ehdr, phdr, 0, segx, ver, sup, 0x30, 0)
    for onde, parte in ((pid, struct.pack(">QIIQQ", 0x1010000001000003, 0x1000002, 4, 1 << 48, 0)), (ehdr, e[:n_eh]), (phdr, e[n_eh:n_eh + n_ph]),
                        (segx, struct.pack(">QQIIQ", H + 0x1000, len(e) - 0x1000, 1, 0, 0)), (ver, struct.pack(">IIII", 1, 0, 16, 0)), (sup, struct.pack(">IIQ", 1, 0x30, 0) + bytes(32))):
        o = o.ljust(onde, b"\0") + parte
    return o.ljust(H, b"\0") + e

EBOOT, SPU = elf(64, 0x250410, b"programa inventado " * 400), elf(32, 0xD0, b"spu inventada " * 300)

def arquivos(serial=b"BLES00452"):
    return {"PS3_GAME/PARAM.SFO": b"\0PSF" + serial.rjust(200, b"\0"), "PS3_GAME/USRDIR/EBOOT.BIN": self_de_teste(EBOOT),
            "PS3_GAME/USRDIR/NisGraphics.spu.self": self_de_teste(SPU), "PS3_GAME/USRDIR/Data/BG_en.dat": b"NISPACK\0" + os.urandom(3 * S + 77),
            "PS3_GAME/USRDIR/Data/SOM.dat": os.urandom(9 * S), "PS3_UPDATE/PS3UPDAT.PUP": b"SCEUF" + bytes(S)}

def criar_iso(arqs, serial=b"BLES-00452"):
    """ISO 9660 minima; devolve os bytes abertos e os setores que o disco cifra"""
    pastas = sorted({"/".join(n.split("/")[:i]) for n in arqs for i in range(n.count("/") + 1)}, key=lambda p: (p.count("/") + bool(p), p))
    onde, prox = {}, 20
    for p in pastas:
        onde[p] = (prox, S)
        prox += 1
    aberto_ate, prox = prox + 2, prox + 3
    fim_cifrado = None
    for n in sorted(arqs, key=lambda n: n.startswith("PS3_UPDATE")):
        if n.startswith("PS3_UPDATE") and fim_cifrado is None:
            fim_cifrado = prox
            prox += 1
        onde[n] = (prox, len(arqs[n]))
        prox += (len(arqs[n]) + S - 1) // S
    ambos = lambda v, n: v.to_bytes(n, "little") + v.to_bytes(n, "big")
    def reg(nome, alvo, pasta):
        nome = nome if isinstance(nome, bytes) else nome.encode() + (b"" if pasta else b";1")
        r = bytes([0]) + ambos(onde[alvo][0], 4) + ambos(onde[alvo][1], 4) + bytes(7) + bytes([2 if pasta else 0, 0, 0]) + ambos(1, 2) + bytes([len(nome)]) + nome
        return bytes([len(r) + 1 + (len(r) + 1) % 2]) + r + bytes((len(r) + 1) % 2)
    d = bytearray(prox * S)
    d[0:24] = struct.pack(">IIIIII", 2, 0, 0, aberto_ate, fim_cifrado, prox - 1)
    d[S:S + 48] = b"PlayStation3".ljust(16, b"\0") + serial.ljust(32)
    pvd = bytearray(S)
    pvd[:6], pvd[156:190] = b"\1CD001", reg(b"\0", "", True)
    d[16 * S:17 * S], d[17 * S:17 * S + 6] = pvd, b"\xffCD001"
    for p in pastas:
        filhos = [n for n in list(arqs) + pastas if n and n.rpartition("/")[0] == p and n != p]
        c = reg(b"\0", p, True) + reg(b"\1", p.rpartition("/")[0], True) + b"".join(reg(n.rpartition("/")[2], n, n in pastas) for n in sorted(filhos))
        d[onde[p][0] * S:onde[p][0] * S + len(c)] = c
    for n, v in arqs.items():
        d[onde[n][0] * S:onde[n][0] * S + len(v)] = v
    return bytes(d), (aberto_ate + 1, fim_cifrado)

def cifrar(d, trecho, chave=CHAVE):
    from Crypto.Cipher import AES
    d = bytearray(d)
    for s in range(*trecho):
        d[s * S:s * S + S] = AES.new(chave, AES.MODE_CBC, s.to_bytes(16, "big")).encrypt(bytes(d[s * S:s * S + S]))
    return bytes(d)

class Disco(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)
        self.port, self.fora = self.dir / "PORT", self.dir / "isos"
        self.port.mkdir()
        self.fora.mkdir()
        self.usr = self.port / "PS3_GAME/USRDIR"
        self.arqs = arquivos()
        self.aberta, self.trecho = criar_iso(self.arqs)
        P.registro, P.inicio, P.fim = io.StringIO(), 0.0, 100.0
        self.saida, sys.stdout = sys.stdout, io.StringIO()
        self.addCleanup(lambda: setattr(sys, "stdout", self.saida))

    def iso(self, d, nome="jogo.iso"):
        (self.fora / nome).write_bytes(d)
        return self.fora / nome

    def confere(self):
        for n, v in self.arqs.items():
            if n.startswith("PS3_GAME"):
                self.assertEqual((self.port / n).read_bytes(), v, n)

    def falha(self, codigo, *a):
        with self.assertRaises(P.Falha) as e:
            P.da_iso(*a)
        self.assertEqual(e.exception.codigo, codigo)
        self.assertFalse(self.usr.exists())

    def test_aberta_nao_pede_chave(self):
        P.da_iso(self.iso(self.aberta), self.usr)
        self.confere()

    def test_cifrada_com_a_chave_dada(self):
        k = self.dir / "minha.dkey"
        k.write_text(CHAVE.hex().upper() + "\r\n")
        i = self.iso(cifrar(self.aberta, self.trecho))
        P.da_iso(i, self.usr, k)
        self.confere()
        self.assertNotIn(CHAVE.hex(), (P.registro.getvalue() + sys.stdout.getvalue()).lower())
        self.assertEqual(i.read_bytes(), cifrar(self.aberta, self.trecho))

    def test_acha_a_chave_ao_lado(self):
        (self.fora / "outro.dkey").write_text("00" * 16)
        (self.fora / "jogo.key").write_bytes(CHAVE)
        P.da_iso(self.iso(cifrar(self.aberta, self.trecho)), self.usr)
        self.confere()

    def test_sem_chave_e_com_chave_errada(self):
        i = self.iso(cifrar(self.aberta, self.trecho))
        self.falha("isocifrada", i, self.usr)
        k = self.dir / "errada.dkey"
        k.write_text("ab" * 16)
        self.falha("chave", i, self.usr, k)
        k.write_text("isto nao e uma chave")
        self.falha("chave", i, self.usr, k)

    def test_outro_jogo(self):
        d, t = criar_iso(arquivos(b"BLUS30727"))
        k = self.dir / "k.dkey"
        k.write_text(CHAVE.hex())
        self.falha("isoversao", self.iso(cifrar(d, t)), self.usr, k)

    def test_cortada(self):
        self.falha("iso", self.iso(cifrar(self.aberta, self.trecho)[:(self.trecho[1] - 2) * S]), self.usr)

    def test_leituras_em_qualquer_ponto(self):
        with I.Iso(self.iso(cifrar(self.aberta, self.trecho))) as x:
            self.assertTrue(x.usar_chave(CHAVE, x.jogo()))
            for pos, n in ((0, 5), (S - 3, 9), (self.trecho[0] * S - 7, 5000), (self.trecho[0] * S + 1, 1), (self.trecho[1] * S - 100, 4096), (len(self.aberta) - 5, 50), (0, len(self.aberta))):
                self.assertEqual(x.ler(pos, n), self.aberta[pos:pos + n], (pos, n))

    def test_pasta_fica_como_estava(self):
        for n, v in self.arqs.items():
            (self.fora / n).parent.mkdir(parents=True, exist_ok=True)
            (self.fora / n).write_bytes(v)
        antes = sorted(p.as_posix() for p in self.fora.rglob("*"))
        for escolha in (self.fora, self.fora / "PS3_GAME", self.fora / "PS3_GAME/USRDIR"):
            P.da_pasta(escolha, self.usr)
            self.confere()
        self.assertEqual(antes, sorted(p.as_posix() for p in self.fora.rglob("*")))

    def abrir(self, faz):
        """abrir_programas com um RPCS3 de mentira: faz(argumentos) no lugar do programa"""
        P.da_iso(self.iso(self.aberta), self.usr)
        trocas = {"baixar": lambda *a: None, "rodar": lambda cmd, *a, **k: (Path(next(c[2:] for c in map(str, cmd) if c.startswith("-o"))).mkdir(), 0)[1] if "x" in cmd else faz(cmd),
                  "PINOS": {**P.PINOS, "jogo": {**P.PINOS["jogo"], "carregado": P.codigo_do_elf(self.esperado)}}}
        antes = {n: getattr(P, n) for n in trocas}
        self.addCleanup(lambda: [setattr(P, n, v) for n, v in antes.items()])
        for n, v in trocas.items():
            setattr(P, n, v)
        P.abrir_programas(self.port, self.usr)

    def decifra(self, cmd):
        for a in cmd[2::2]:
            Path(a).with_suffix(".elf").write_bytes(Path(a).read_bytes()[0x1000:])
        return 0

    def test_abre_os_dois_programas(self):
        self.esperado = self.dir / "e.elf"
        self.esperado.write_bytes(EBOOT)
        self.abrir(self.decifra)
        self.assertEqual((self.usr / "EBOOT.elf").read_bytes(), EBOOT)
        self.assertEqual((self.usr / "NisGraphics.spu.elf").read_bytes(), SPU)
        self.assertFalse((self.port / "preparo/ferramentas/rpcs3").exists())

    def test_programa_que_nao_abriu_ou_de_outra_versao(self):
        self.esperado = self.dir / "e.elf"
        self.esperado.write_bytes(EBOOT)
        for faz, codigo in ((lambda c: 0xC0000135, "abrir"), (self.decifra, "versao")):
            if codigo == "versao":
                self.esperado.write_bytes(SPU)
            with self.assertRaises(P.Falha) as e:
                self.abrir(faz)
            self.assertEqual(e.exception.codigo, codigo)
            self.assertFalse((self.usr / "EBOOT.elf").exists())

if __name__ == "__main__":
    if len(sys.argv) == 2 and not sys.argv[1].startswith("-"):
        onde = Path(sys.argv[1])
        onde.mkdir(parents=True, exist_ok=True)
        d, t = criar_iso(arquivos())
        (onde / "aberta.iso").write_bytes(d)
        (onde / "cifrada.iso").write_bytes(cifrar(d, t))
        (onde / "cifrada.dkey").write_text(CHAVE.hex())
        print("trecho cifrado", t, "EBOOT", hex(len(EBOOT)))
    else:
        unittest.main()
