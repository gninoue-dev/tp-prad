"""Joue de vraies parties contre les trois serveurs. Usage : make test"""
import base64, os, socket, struct, subprocess, sys, threading, time, urllib.request
bilan = [0, 0]
def verifier(nom, ok): bilan[not ok] += 1; print(("OK    " if ok else "ÉCHEC ") + nom)
def port_libre():
    with socket.socket() as s: s.bind(("", 0)); return s.getsockname()[1]
def lancer(*cmd):
    port = port_libre(); p = subprocess.Popen([*cmd, str(port)], stdout=subprocess.DEVNULL); return p, port
def connecter(port):
    for _ in range(50):
        try: return socket.create_connection(("127.0.0.1", port), timeout=5)
        except ConnectionRefusedError: time.sleep(.1)
    raise SystemExit("serveur injoignable")

for nom, cmd in (("TP1 C++", ["tp1/serveur"]), ("TP1 Python", [sys.executable, "tp1/server.py"])):
    p, port = lancer(*cmd); c = connecter(port)
    dire = lambda t: (c.sendall(t.encode()), c.recv(1024).decode())[1]
    verifier(nom + " : consigne", "compris entre 0 et 100" in c.recv(1024).decode())
    verifier(nom + " : texte refusé", "valide" in dire("abc")); verifier(nom + " : décimale refusée", "valide" in dire("4.5"))
    verifier(nom + " : hors limites refusé", "entre 0 et 100" in dire("101") and "entre 0 et 100" in dire("-1"))
    bas, haut, essais = 0, 100, 0
    while essais < 8:
        essais += 1; m = (bas + haut) // 2; r = dire(str(m))
        if r == "Bravo": break
        if r == "Grand": haut = m - 1
        else: bas = m + 1
    verifier(f"{nom} : trouvé par dichotomie en {essais} essais", r == "Bravo"); verifier(nom + " : le serveur s'arrête", p.wait(3) == 0)
    p, port = lancer(*cmd); c = connecter(port); c.recv(1024); c.close(); verifier(nom + " : départ du client géré", p.wait(3) == 0)

class WS:
    def __init__(self, port, role=None):
        self.s = connecter(port); cle = base64.b64encode(os.urandom(16)).decode()
        req = f"GET /ws HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {cle}\r\n\r\n".encode()
        self.s.sendall(req[:30]); time.sleep(.05); self.s.sendall(req[30:])
        self.tete = b""
        while not self.tete.endswith(b"\r\n\r\n"): self.tete += self.s.recv(1)
        self.cle = cle
        if role: self.dire(role)
    def trame(self, t, op=1): m = os.urandom(4); d = t.encode(); return bytes([0x80 | op, 0x80 | len(d)]) + m + bytes(x ^ m[i % 4] for i, x in enumerate(d))
    def dire(self, t): self.s.sendall(self.trame(t))
    def lu(self, n):
        d = b""
        while len(d) < n:
            x = self.s.recv(n - len(d))
            if not x: raise EOFError
            d += x
        return d
    def recv(self):
        a, n = self.lu(2)
        if n == 126: n = struct.unpack(">H", self.lu(2))[0]
        self.op = a & 15; return self.lu(n).decode()
    def jusqua(self, debut):
        while True:
            m = self.recv()
            if m.startswith(debut): return m

p, port = lancer("tp2/serveur")
connecter(port).close()
verifier("TP2 : page servie", b"Devinette" in urllib.request.urlopen(f"http://127.0.0.1:{port}/").read())
import hashlib
w = WS(port); verifier("TP2 : poignée de main", base64.b64encode(hashlib.sha1((w.cle + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()) in w.tete); w.s.close()
parti = WS(port, "PROPOSEUR"); parti.jusqua("SALLE:"); parti.s.close(); time.sleep(.6)
prop = WS(port, "PROPOSEUR"); salle = prop.jusqua("SALLE:").split(":")[1]
dev = WS(port, "DEVINEUR"); verifier("TP2 : la salle abandonnée est ignorée", dev.jusqua("SALLE:").split(":")[1] == salle)
prop.jusqua("OK:"); prop.dire("150"); verifier("TP2 : secret hors limites refusé", "entre 0 et 100" in prop.jusqua("ERREUR:"))
prop.dire("42"); dev.jusqua("OK:"); dev.dire("x"); verifier("TP2 : texte refusé", "valide" in dev.recv())
dev.dire("50"); a = dev.recv(); t = dev.trame("10")
for o in t: dev.s.sendall(bytes([o])); time.sleep(.005)
verifier("TP2 : trame reçue octet par octet", (a, dev.recv()) == ("GRAND", "PETIT"))
dev.s.sendall(dev.trame("41") + dev.trame("43")); verifier("TP2 : deux trames collées", (dev.recv(), dev.recv()) == ("PETIT", "GRAND"))
dev.s.sendall(dev.trame("yo", 9)); verifier("TP2 : ping, pong", dev.recv() == "yo" and dev.op == 10)
dev.dire("42"); verifier("TP2 : bravo et bilan", dev.recv() == "BRAVO" and dev.recv() == "FIN:5" and prop.jusqua("FIN:") == "FIN:5")
def partie(i, ok):
    a = WS(port, "PROPOSEUR"); a.jusqua("OK:"); a.dire(str(i)); a.jusqua("FIN:"); ok.append(i)
def deviner(ok):
    d = WS(port, "DEVINEUR"); d.jusqua("OK:"); bas, haut = 0, 100
    while True:
        m = (bas + haut) // 2; d.dire(str(m)); r = d.recv()
        if r == "BRAVO": ok.append(m); return
        if r == "GRAND": haut = m - 1
        else: bas = m + 1
P, D = [], []; T = [threading.Thread(target=partie, args=(i * 9, P)) for i in range(10)] + [threading.Thread(target=deviner, args=(D,)) for _ in range(10)]
for t in T: t.start()
for t in T: t.join(20)
verifier("TP2 : dix parties en même temps", sorted(P) == sorted(D) == [i * 9 for i in range(10)])
a = WS(port, "PROPOSEUR"); d = WS(port, "DEVINEUR"); a.jusqua("OK:"); a.s.close(); verifier("TP2 : départ du proposeur annoncé", "deconnecte" in d.jusqua("ERREUR:"))
a = WS(port, "PROPOSEUR"); d = WS(port, "DEVINEUR"); a.jusqua("OK:"); a.dire("5"); d.jusqua("OK:"); d.s.close(); verifier("TP2 : départ du devineur annoncé", a.jusqua("FIN:") == "FIN:0")
verifier("TP2 : le serveur tourne toujours", p.poll() is None); p.terminate()
print(f"{bilan[0]} réussis, {bilan[1]} échoués"); sys.exit(bool(bilan[1]))
