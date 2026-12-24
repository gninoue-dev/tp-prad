#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <optional>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT        5000
#define BUFFER_SIZE 4096

// La page du jeu est directement dans le programme, du coup il n'y a qu'un seul fichier à lancer
static const std::string HTML_PAGE = R"RAWHTML(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Devinette</title>
<!-- polices facultatives : le jeu marche aussi sans internet -->
<link rel="stylesheet" media="print" onload="this.media='all'" href="https://fonts.googleapis.com/css2?family=Share+Tech+Mono&amp;family=Orbitron:wght@700&amp;display=swap">
<style>
  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  :root {
    --bg:     #080a0f;
    --panel:  #0d1117;
    --border: #1e2a3a;
    --accent: #00d4ff;
    --green:  #00ff9d;
    --orange: #ff9d00;
    --red:    #ff4060;
    --text:   #e0eaf5;
    --muted:  #4a5568;
  }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Share Tech Mono', monospace;
    min-height: 100vh;
    display: flex;
    align-items: center;
    justify-content: center;
    overflow: hidden;
  }

  /* Grille de fond */
  body::before {
    content: '';
    position: fixed;
    inset: 0;
    background-image:
      linear-gradient(rgba(0,212,255,.03) 1px, transparent 1px),
      linear-gradient(90deg, rgba(0,212,255,.03) 1px, transparent 1px);
    background-size: 40px 40px;
    pointer-events: none;
  }

  .card {
    width: min(460px, 94vw);
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 36px 32px;
    position: relative;
    box-shadow: 0 0 60px rgba(0,212,255,.06);
  }

  .card::before {
    content: '';
    position: absolute;
    top: -1px; left: 20%; right: 20%;
    height: 2px;
    background: linear-gradient(90deg, transparent, var(--accent), transparent);
  }

  h1 {
    font-family: 'Orbitron', sans-serif;
    font-size: 2rem;
    letter-spacing: .2em;
    text-align: center;
    color: var(--accent);
    text-shadow: 0 0 20px rgba(0,212,255,.4);
    margin-bottom: 6px;
  }

  .subtitle {
    text-align: center;
    color: var(--muted);
    font-size: .8rem;
    margin-bottom: 32px;
    letter-spacing: .1em;
  }

  label {
    display: block;
    font-size: .75rem;
    color: var(--muted);
    letter-spacing: .12em;
    margin-bottom: 6px;
  }

  input[type=text], input[type=number] {
    width: 100%;
    background: #060810;
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 12px 16px;
    color: var(--text);
    font-family: 'Share Tech Mono', monospace;
    font-size: 1.1rem;
    outline: none;
    transition: border-color .2s, box-shadow .2s;
    margin-bottom: 20px;
  }

  input[type=text]:focus, input[type=number]:focus {
    border-color: var(--accent);
    box-shadow: 0 0 12px rgba(0,212,255,.15);
  }

  .roles {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 10px;
    margin-bottom: 24px;
  }

  .role-btn {
    padding: 14px;
    border: 1px solid var(--border);
    border-radius: 8px;
    background: transparent;
    color: var(--muted);
    font-family: 'Share Tech Mono', monospace;
    font-size: .85rem;
    cursor: pointer;
    text-align: center;
    transition: all .2s;
  }

  .role-btn:hover { border-color: var(--accent); color: var(--text); }

  .role-btn.active-proposeur {
    border-color: var(--accent);
    color: var(--accent);
    background: rgba(0,212,255,.06);
    box-shadow: 0 0 16px rgba(0,212,255,.1);
  }

  .role-btn.active-devineur {
    border-color: var(--orange);
    color: var(--orange);
    background: rgba(255,157,0,.06);
    box-shadow: 0 0 16px rgba(255,157,0,.1);
  }

  .btn {
    width: 100%;
    padding: 14px;
    border: none;
    border-radius: 8px;
    font-family: 'Share Tech Mono', monospace;
    font-size: 1rem;
    letter-spacing: .1em;
    cursor: pointer;
    transition: all .2s;
  }

  .btn-accent {
    background: var(--accent);
    color: var(--bg);
  }
  .btn-accent:hover { box-shadow: 0 0 20px rgba(0,212,255,.4); }

  .btn-orange {
    background: var(--orange);
    color: var(--bg);
  }
  .btn-orange:hover { box-shadow: 0 0 20px rgba(255,157,0,.4); }

  .btn:disabled { opacity: .4; cursor: not-allowed; }

  .statut {
    text-align: center;
    font-size: .9rem;
    min-height: 22px;
    margin: 12px 0;
    transition: color .3s;
  }

  .big-result {
    text-align: center;
    font-family: 'Orbitron', sans-serif;
    font-size: 2rem;
    min-height: 56px;
    margin: 16px 0;
    transition: all .3s;
  }

  .tent-count {
    text-align: center;
    color: var(--muted);
    font-size: .8rem;
    margin-bottom: 16px;
  }

  /* Log historique */
  .log {
    background: #060810;
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 10px 14px;
    height: 160px;
    overflow-y: auto;
    font-size: .8rem;
    margin-top: 16px;
    scrollbar-width: thin;
    scrollbar-color: var(--border) transparent;
  }

  .log-line { padding: 2px 0; }
  .log-line.grand  { color: var(--red); }
  .log-line.petit  { color: var(--orange); }
  .log-line.bravo  { color: var(--green); }
  .log-line.info   { color: var(--accent); }
  .log-line.muted  { color: var(--muted); }

  .salle-badge {
    display: inline-block;
    background: rgba(0,212,255,.08);
    border: 1px solid rgba(0,212,255,.2);
    color: var(--accent);
    font-size: .7rem;
    padding: 3px 10px;
    border-radius: 20px;
    margin-bottom: 20px;
  }

  .hidden { display: none; }

  /* Pulse animation */
  @keyframes pulse {
    0%, 100% { opacity: 1; }
    50%       { opacity: .4; }
  }
  .pulsing { animation: pulse 1.4s infinite; }
</style>
</head>
<body>
<div class="card">

  <!-- ECRAN CONNEXION -->
  <div id="screen-connect">
    <h1>DEVINETTE</h1>
    <p class="subtitle">JEU DISTRIBUE CLIENT &mdash; SERVEUR</p>

    <label>ADRESSE DU SERVEUR</label>
    <input type="text" id="ip-input" placeholder="192.168.1.10" />

    <label>MON ROLE</label>
    <div class="roles">
      <button class="role-btn active-proposeur" id="btn-proposeur" onclick="selectRole('PROPOSEUR')">
        PROPOSEUR<br><span style="font-size:.7rem;opacity:.6">Client 1</span>
      </button>
      <button class="role-btn" id="btn-devineur" onclick="selectRole('DEVINEUR')">
        DEVINEUR<br><span style="font-size:.7rem;opacity:.6">Client 2</span>
      </button>
    </div>

    <div class="statut" id="connect-statut"></div>
    <button class="btn btn-accent" id="btn-connect" onclick="connecter()">SE CONNECTER</button>
  </div>

  <!-- ECRAN PROPOSEUR -->
  <div id="screen-proposeur" class="hidden">
    <h1>PROPOSEUR</h1>
    <div style="text-align:center"><span class="salle-badge" id="badge-salle-p"></span></div>

    <label>NOMBRE SECRET (0 - 100)</label>
    <input type="number" id="secret-input" min="0" max="100" placeholder="42" />

    <div class="statut" id="prop-statut"></div>
    <button class="btn btn-accent" id="btn-envoyer-secret" onclick="envoyerSecret()">
      ENVOYER LE NOMBRE
    </button>

    <div class="log" id="log-prop"></div>
  </div>

  <!-- ECRAN DEVINEUR -->
  <div id="screen-devineur" class="hidden">
    <h1>DEVINEUR</h1>
    <div style="text-align:center"><span class="salle-badge" id="badge-salle-d"></span></div>

    <label>VOTRE PROPOSITION (0 - 100)</label>
    <input type="number" id="guess-input" min="0" max="100" placeholder="50"
           onkeydown="if(event.key==='Enter') envoyerReponse()" />

    <div class="tent-count" id="tent-count">Tentatives : 0</div>
    <div class="big-result" id="big-result">---</div>

    <button class="btn btn-orange" id="btn-deviner" onclick="envoyerReponse()">
      ENVOYER MA REPONSE
    </button>

    <div class="log" id="log-dev"></div>
  </div>

</div>

<script>
  let ws = null;
  let role = 'PROPOSEUR';
  let tentatives = 0;

  // Met à jour le style des boutons selon le rôle choisi
  function selectRole(r) {
    role = r;
    document.getElementById('btn-proposeur').className =
      'role-btn' + (r === 'PROPOSEUR' ? ' active-proposeur' : '');
    document.getElementById('btn-devineur').className =
      'role-btn' + (r === 'DEVINEUR' ? ' active-devineur' : '');
  }

  // Ouvre la connexion WebSocket et envoie le rôle dès l'ouverture
  function connecter() {
    const ip = document.getElementById('ip-input').value.trim();
    if (!ip) { setStatut('connect-statut', 'Entrez une adresse IP.', 'var(--red)'); return; }

    setStatut('connect-statut', 'Connexion...', 'var(--muted)');
    document.getElementById('btn-connect').disabled = true;

    ws = new WebSocket('ws://' + ip + ':' + (location.port || 5000) + '/ws');

    ws.onopen = () => {
      ws.send(role);
    };

    ws.onmessage = (evt) => {
      handleMessage(evt.data);
    };

    ws.onerror = () => {
      setStatut('connect-statut', 'Connexion echouee.', 'var(--red)');
      document.getElementById('btn-connect').disabled = false;
    };

    ws.onclose = () => {
      console.log('WebSocket ferme');
    };
  }

  // Traite les messages reçus du serveur et met à jour l'interface
  function handleMessage(msg) {
    if (msg.startsWith('ERREUR:')) {
      alert(msg.slice(7));
      for (const id of ['btn-connect', 'btn-envoyer-secret', 'btn-deviner']) document.getElementById(id).disabled = false;
      return;
    }

    if (msg.startsWith('SALLE:')) {
      // Format : SALLE:id:message
      const parts = msg.split(':', 3);
      const salleId = parts[1];
      const texte   = parts[2] || '';

      show(role === 'PROPOSEUR' ? 'screen-proposeur' : 'screen-devineur');
      hide('screen-connect');

      if (role === 'PROPOSEUR') {
        document.getElementById('badge-salle-p').textContent = 'SALLE #' + salleId;
        setStatut('prop-statut', texte, 'var(--muted)');
        logAppend('log-prop', texte, 'muted');
      } else {
        document.getElementById('badge-salle-d').textContent = 'SALLE #' + salleId;
        setStatut('', texte, '');
        logAppend('log-dev', texte, 'info');
      }
      return;
    }

    if (msg.startsWith('OK:')) {
      const texte = msg.slice(3);
      if (role === 'PROPOSEUR') {
        setStatut('prop-statut', texte, 'var(--green)');
        logAppend('log-prop', texte, 'info');
        document.getElementById('btn-envoyer-secret').disabled = false;
        document.getElementById('secret-input').disabled = false;
        document.getElementById('secret-input').focus();
      } else {
        logAppend('log-dev', texte, 'info');
      }
      return;
    }

    if (msg.startsWith('ATTENTE:')) {
      const texte = msg.slice(8);
      setStatut('prop-statut', texte, 'var(--green)');
      logAppend('log-prop', '[ Nombre enregistre ]', 'info');
      document.getElementById('btn-envoyer-secret').disabled = true;
      document.getElementById('secret-input').disabled = true;
      return;
    }

    if (msg.startsWith('STATUT:')) {
      const texte = msg.slice(7);
      const cls   = texte.includes('GRAND') ? 'grand'
                  : texte.includes('PETIT') ? 'petit'
                  : texte.includes('BRAVO') ? 'bravo' : 'info';
      setStatut('prop-statut', texte, cls === 'grand' ? 'var(--red)'
                                    : cls === 'petit' ? 'var(--orange)'
                                    : cls === 'bravo' ? 'var(--green)' : 'var(--accent)');
      logAppend('log-prop', texte, cls);
      return;
    }

    if (msg === 'GRAND') {
      tentatives++;
      setBigResult('TROP GRAND', 'var(--red)');
      document.getElementById('tent-count').textContent = 'Tentatives : ' + tentatives;
      const val = document.getElementById('guess-input').value;
      logAppend('log-dev', '#' + tentatives + ' | ' + val + ' -> TROP GRAND', 'grand');
      document.getElementById('guess-input').value = '';
      document.getElementById('btn-deviner').disabled = false;
      document.getElementById('guess-input').focus();
      return;
    }

    if (msg === 'PETIT') {
      tentatives++;
      setBigResult('TROP PETIT', 'var(--orange)');
      document.getElementById('tent-count').textContent = 'Tentatives : ' + tentatives;
      const val = document.getElementById('guess-input').value;
      logAppend('log-dev', '#' + tentatives + ' | ' + val + ' -> TROP PETIT', 'petit');
      document.getElementById('guess-input').value = '';
      document.getElementById('btn-deviner').disabled = false;
      document.getElementById('guess-input').focus();
      return;
    }

    if (msg === 'BRAVO') {
      tentatives++;
      setBigResult('BRAVO !', 'var(--green)');
      document.getElementById('tent-count').textContent = 'Tentatives : ' + tentatives;
      const val = document.getElementById('guess-input').value;
      logAppend('log-dev', '#' + tentatives + ' | ' + val + ' -> BRAVO !', 'bravo');
      return;
    }

    if (msg.startsWith('FIN:')) {
      const nb = msg.slice(4);
      setTimeout(() => {
        alert(nb === '0' ? 'Partie annulee.' : 'Partie terminee en ' + nb + ' tentative(s) !');
        location.reload();
      }, 400);
      return;
    }
  }

  // Envoie le nombre secret saisi par le proposeur
  function envoyerSecret() {
    const val = parseInt(document.getElementById('secret-input').value);
    if (isNaN(val) || val < 0 || val > 100) {
      setStatut('prop-statut', 'Entrez un entier entre 0 et 100.', 'var(--red)');
      return;
    }
    ws.send(String(val));
    document.getElementById('btn-envoyer-secret').disabled = true;
  }

  // Envoie la proposition du devineur
  function envoyerReponse() {
    const val = parseInt(document.getElementById('guess-input').value);
    if (isNaN(val) || val < 0 || val > 100) {
      logAppend('log-dev', 'Entrez un entier entre 0 et 100.', 'grand');
      return;
    }
    document.getElementById('btn-deviner').disabled = true;
    ws.send(String(val));
  }

  function show(id) { document.getElementById(id).classList.remove('hidden'); }
  function hide(id) { document.getElementById(id).classList.add('hidden'); }

  function setStatut(id, txt, color) {
    if (!id) return;
    const el = document.getElementById(id);
    if (!el) return;
    el.textContent = txt;
    el.style.color = color;
  }

  function setBigResult(txt, color) {
    const el = document.getElementById('big-result');
    el.textContent = txt;
    el.style.color = color;
  }

  function logAppend(logId, msg, cls) {
    const box = document.getElementById(logId);
    if (!box) return;
    const line = document.createElement('div');
    line.className = 'log-line ' + (cls || '');
    line.textContent = '> ' + msg;
    box.appendChild(line);
    box.scrollTop = box.scrollHeight;
  }

  // Pré-remplir le champ IP avec l'hôte courant
  window.onload = () => {
    document.getElementById('ip-input').value = location.hostname;
  };
</script>
</body>
</html>
)RAWHTML";

// décale les bits vers la gauche en les faisant revenir à droite, SHA1 en a besoin
static uint32_t rol32(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

/* Ce code permet de calculer la clé que le navigateur attend pour ouvrir le WebSocket :
   un SHA1 puis un encodage en Base64. On l'a écrit nous-mêmes, sans bibliothèque (RFC 6455). */
static std::string sha1_b64(const std::string& input) {
    uint32_t h0=0x67452301, h1=0xEFCDAB89, h2=0x98BADCFE, h3=0x10325476, h4=0xC3D2E1F0;
    std::string msg = input;
    uint64_t bit_len = msg.size() * 8;
    msg += (char)0x80;
    while (msg.size() % 64 != 56) msg += (char)0;
    for (int i = 7; i >= 0; i--) msg += (char)((bit_len >> (i*8)) & 0xFF);

    for (size_t i = 0; i < msg.size(); i += 64) {
        uint32_t w[80];
        for (int j = 0; j < 16; j++) {
            w[j] = ((uint8_t)msg[i+j*4]   << 24) | ((uint8_t)msg[i+j*4+1] << 16)
                 | ((uint8_t)msg[i+j*4+2] <<  8) |  (uint8_t)msg[i+j*4+3];
        }
        for (int j = 16; j < 80; j++) w[j] = rol32(w[j-3]^w[j-8]^w[j-14]^w[j-16],1);
        uint32_t a=h0,b=h1,c=h2,d=h3,e=h4;
        for (int j = 0; j < 80; j++) {
            uint32_t f, k;
            if      (j < 20) { f=(b&c)|((~b)&d); k=0x5A827999; }
            else if (j < 40) { f=b^c^d;           k=0x6ED9EBA1; }
            else if (j < 60) { f=(b&c)|(b&d)|(c&d);k=0x8F1BBCDC; }
            else             { f=b^c^d;           k=0xCA62C1D6; }
            uint32_t tmp = rol32(a,5)+f+e+k+w[j];
            e=d; d=c; c=rol32(b,30); b=a; a=tmp;
        }
        h0+=a; h1+=b; h2+=c; h3+=d; h4+=e;
    }
    uint8_t hash[20];
    auto put = [&](int off, uint32_t v) {
        hash[off]=(v>>24)&0xFF; hash[off+1]=(v>>16)&0xFF;
        hash[off+2]=(v>>8)&0xFF; hash[off+3]=v&0xFF;
    };
    put(0,h0); put(4,h1); put(8,h2); put(12,h3); put(16,h4);

    static const char* b64c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (int i = 0; i < 20; i += 3) {
        int remain = std::min(3, 20 - i);
        uint32_t val = 0;
        for (int j = 0; j < remain; j++) val |= ((uint32_t)hash[i+j]) << (16 - j*8);
        out += b64c[(val>>18)&63];
        out += b64c[(val>>12)&63];
        out += (remain > 1) ? b64c[(val>>6)&63]  : '=';
        out += (remain > 2) ? b64c[(val   )&63]  : '=';
    }
    return out;
}

// emballe un texte dans une trame WebSocket (0x1 veut dire texte)
static std::string ws_encode(const std::string& payload) {
    std::string frame;
    frame += (char)0x81;
    size_t len = payload.size();
    if (len < 126) {
        frame += (char)len;
    } else if (len < 65536) {
        frame += (char)126;
        frame += (char)(len >> 8);
        frame += (char)(len & 0xFF);
    }
    frame += payload;
    return frame;
}

// une salle, c'est deux joueurs : celui qui choisit le nombre et celui qui devine
struct Salle {
    int    id;
    int    fd_proposeur = -1;
    int    fd_devineur  = -1;
};

std::mutex           g_mutex;
std::map<int, Salle> g_salles;
std::atomic<int>     g_next_id{1};

// on écrit le numéro de la salle devant, sinon avec plusieurs parties on s'y perd
void log_srv(int salle, const std::string& msg) {
    std::lock_guard<std::mutex> lk(g_mutex);
    if (salle > 0)
        std::cout << "[Salle " << salle << "] " << msg << "\n";
    else
        std::cout << "[Serveur] " << msg << "\n";
}

void ws_send(int fd, const std::string& msg) {
    if (fd < 0) return;
    std::string frame = ws_encode(msg);
    send(fd, frame.c_str(), frame.size(), MSG_NOSIGNAL);
}

// TCP peut couper un message en plusieurs morceaux, du coup on lit jusqu'à avoir les n octets
static bool recv_exact(int fd, uint8_t* buf, size_t n) {
    while (n > 0) {
        ssize_t lu = recv(fd, buf, n, 0);
        if (lu <= 0) return false;
        buf += lu;
        n -= lu;
    }
    return true;
}

// Lit un message du joueur. Si le joueur est parti ou envoie n'importe quoi, on ne rend rien (nullopt).
std::optional<std::string> ws_recv(int fd) {
    while (true) {
        uint8_t tete[2], ext[2], mask[4];
        if (!recv_exact(fd, tete, 2)) return std::nullopt;
        size_t len = tete[1] & 0x7F;
        if (len == 126) {
            if (!recv_exact(fd, ext, 2)) return std::nullopt;
            len = (ext[0] << 8) | ext[1];
        }
        // un navigateur masque toujours ses messages, et les nôtres sont courts : tout le reste est refusé
        if (!(tete[1] & 0x80) || len > 1024 || !recv_exact(fd, mask, 4)) return std::nullopt;
        std::string msg(len, '\0');
        if (!recv_exact(fd, (uint8_t*)msg.data(), len)) return std::nullopt;
        for (size_t i = 0; i < len; i++) msg[i] ^= mask[i % 4];

        int opcode = tete[0] & 0x0F;
        if (opcode == 0x1) return msg;               // texte
        if (opcode == 0x8) return std::nullopt;      // le joueur ferme la connexion
        if (opcode == 0x9) {                         // le navigateur vérifie qu'on est là, on répond
            std::string pong = ws_encode(msg);
            pong[0] = (char)0x8A;
            send(fd, pong.data(), pong.size(), MSG_NOSIGNAL);
        }
    }
}

/* Ce code permet de savoir si le joueur a fermé la page pendant qu'il attend.
   On regarde ce qui arrive sans le consommer. */
static bool parti(int fd) {
    uint8_t o;
    ssize_t n = recv(fd, &o, 1, MSG_PEEK | MSG_DONTWAIT);
    return n == 0 || (n == 1 && (o & 0x0F) == 0x8);
}

// une partie complète, chaque salle a son propre thread
void gerer_partie(int salle_id) {
    Salle s;
    {   // on copie pendant que c'est verrouillé, car les autres threads touchent aussi à la table des salles
        std::lock_guard<std::mutex> lk(g_mutex);
        s = g_salles[salle_id];
    }
    log_srv(salle_id, "Partie lancee !");

    ws_send(s.fd_proposeur, "OK:Entrez le nombre secret (0-100): ");

    // on attend un nombre correct de celui qui propose
    int secret = -1;
    while (true) {
        auto recu = ws_recv(s.fd_proposeur);
        if (!recu) {
            ws_send(s.fd_devineur, "ERREUR:Le proposeur s'est deconnecte.");
            close(s.fd_proposeur); close(s.fd_devineur);
            std::lock_guard<std::mutex> lk(g_mutex);
            g_salles.erase(salle_id);
            return;
        }
        const std::string& data = *recu;
        int val = 0;
        try { size_t p=0; val=std::stoi(data,&p); if(p!=data.size()) throw 0; }
        catch (...) { ws_send(s.fd_proposeur,"ERREUR:Entrez un entier valide (0-100):"); continue; }
        if (val < 0 || val > 100) { ws_send(s.fd_proposeur,"ERREUR:Entrez un entier entre 0 et 100:"); continue; }
        secret = val;
        break;
    }

    log_srv(salle_id, "Nombre secret : " + std::to_string(secret));
    ws_send(s.fd_proposeur, "ATTENTE:Nombre enregistre ! En attente du devineur...");
    ws_send(s.fd_devineur,  "OK:Le proposeur a fixe le nombre, devinez (0-100) !");
    ws_send(s.fd_proposeur, "STATUT:Le devineur est pret, la partie commence !");

    struct Tent { int n, v; std::string r; };
    std::vector<Tent> hist;
    int numero = 0;

    // on lit les propositions jusqu'à ce que le nombre soit trouvé
    while (true) {
        auto recu = ws_recv(s.fd_devineur);
        if (!recu) {
            log_srv(salle_id, "Devineur deconnecte.");
            ws_send(s.fd_proposeur, "STATUT:Le devineur s'est deconnecte. Partie annulee.");
            ws_send(s.fd_proposeur, "FIN:0");
            break;
        }
        const std::string& data = *recu;
        int val = 0;
        try { size_t p=0; val=std::stoi(data,&p); if(p!=data.size()) throw 0; }
        catch (...) { ws_send(s.fd_devineur,"ERREUR:Entrez un entier valide"); continue; }
        if (val < 0 || val > 100) { ws_send(s.fd_devineur,"ERREUR:Nombre hors intervalle (0-100)"); continue; }

        numero++;
        std::string res;
        if      (val > secret) { res="GRAND"; ws_send(s.fd_devineur,"GRAND"); }
        else if (val < secret) { res="PETIT"; ws_send(s.fd_devineur,"PETIT"); }
        else                   { res="BRAVO"; ws_send(s.fd_devineur,"BRAVO"); }

        ws_send(s.fd_proposeur, "STATUT:Tentative #" + std::to_string(numero)
                + " -> " + std::to_string(val) + " : " + res);

        hist.push_back({numero, val, res});
        log_srv(salle_id, "#" + std::to_string(numero) + " | "
                + std::to_string(val) + " -> " + res);

        if (res == "BRAVO") {
            std::string fin = "FIN:" + std::to_string(numero);
            ws_send(s.fd_proposeur, fin);
            ws_send(s.fd_devineur,  fin);
            break;
        }
    }

    {
        std::lock_guard<std::mutex> lk(g_mutex);
        std::cout << "\n--- BILAN SALLE " << salle_id << " ---\n";
        std::cout << "Secret : " << secret << "  |  Tentatives : " << numero << "\n";
        for (auto& t : hist)
            std::cout << "  #" << t.n << " | " << t.v << " -> " << t.r << "\n";
        std::cout << "------\n\n";
    }

    close(s.fd_proposeur);
    close(s.fd_devineur);
    std::lock_guard<std::mutex> lk(g_mutex);
    g_salles.erase(salle_id);
}

// découpe les en-têtes HTTP, avec les noms en minuscules pour les retrouver facilement
static std::map<std::string,std::string> parse_headers(const std::string& raw) {
    std::map<std::string,std::string> h;
    std::istringstream ss(raw);
    std::string line;
    std::getline(ss, line); // on saute la première ligne, GET / HTTP/1.1
    while (std::getline(ss, line)) {
        if (line == "\r" || line.empty()) break;
        auto pos = line.find(':');
        if (pos == std::string::npos) continue;
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos+1);
        while (!key.empty() && (key.front()==' '||key.front()=='\r')) key.erase(key.begin());
        while (!key.empty() && (key.back() ==' '||key.back() =='\r')) key.pop_back();
        while (!val.empty() && (val.front()==' '||val.front()=='\r')) val.erase(val.begin());
        while (!val.empty() && (val.back() ==' '||val.back() =='\r')) val.pop_back();
        std::transform(key.begin(), key.end(), key.begin(), ::tolower);
        h[key] = val;
    }
    return h;
}

// Ce code permet de s'occuper d'un visiteur : soit il demande la page, soit il ouvre le WebSocket pour jouer
void gerer_client(int fd, std::string ip) {
    // les en-têtes peuvent arriver en plusieurs fois, on lit jusqu'à la ligne vide
    std::string raw;
    while (raw.find("\r\n\r\n") == std::string::npos) {
        char buf[BUFFER_SIZE];
        int n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0 || raw.size() > 4 * BUFFER_SIZE) { close(fd); return; }
        raw.append(buf, n);
    }
    auto headers = parse_headers(raw);

    // pas de WebSocket demandé, donc on envoie juste la page
    if (headers.find("upgrade") == headers.end() || strcasecmp(headers["upgrade"].c_str(), "websocket") != 0) {
        std::string body = HTML_PAGE;
        std::string resp = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: text/html; charset=utf-8\r\n"
                           "Content-Length: " + std::to_string(body.size()) + "\r\n"
                           "Connection: close\r\n\r\n" + body;
        send(fd, resp.c_str(), resp.size(), MSG_NOSIGNAL);
        close(fd);
        return;
    }

    // on répond 101 avec la clé calculée, et la connexion devient un WebSocket
    std::string ws_key = headers.count("sec-websocket-key") ? headers["sec-websocket-key"] : "";
    std::string accept = sha1_b64(ws_key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11");

    std::string hs = "HTTP/1.1 101 Switching Protocols\r\n"
                     "Upgrade: websocket\r\n"
                     "Connection: Upgrade\r\n"
                     "Sec-WebSocket-Accept: " + accept + "\r\n\r\n";
    send(fd, hs.c_str(), hs.size(), MSG_NOSIGNAL);

    log_srv(0, "WebSocket connecte depuis " + ip);

    std::string role = ws_recv(fd).value_or("");
    if (role.empty()) { close(fd); return; }

    log_srv(0, "Role recu : " + role);

    if (role == "PROPOSEUR") {
        int id = g_next_id++;
        {
            std::lock_guard<std::mutex> lk(g_mutex);
            g_salles[id] = Salle{id, fd, -1};
        }
        ws_send(fd, "SALLE:" + std::to_string(id) + ":Salle #" + std::to_string(id)
                    + " creee. En attente d'un devineur...");
        log_srv(id, "Salle creee par " + ip);

        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            std::lock_guard<std::mutex> lk(g_mutex);
            if (!g_salles.count(id) || g_salles[id].fd_devineur != -1) break;
            if (parti(fd)) { g_salles.erase(id); close(fd); break; } // plus personne ne pourra rejoindre cette salle, on arrête
        }

    } else if (role == "DEVINEUR") {
        int id = -1;
        // on cherche une salle où quelqu'un attend déjà un adversaire
        while (id == -1) {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            if (parti(fd)) { close(fd); return; }
            std::lock_guard<std::mutex> lk(g_mutex);
            for (auto& [sid, s] : g_salles) {
                if (s.fd_devineur == -1 && s.fd_proposeur != -1) {
                    s.fd_devineur = fd;
                    id = sid;
                    break;
                }
            }
        }
        ws_send(fd, "SALLE:" + std::to_string(id) + ":Connecte a la salle #"
                    + std::to_string(id) + " !");
        log_srv(id, "Devineur assigne depuis " + ip);
        std::thread(gerer_partie, id).detach();

    } else {
        ws_send(fd, "ERREUR:Role inconnu");
        close(fd);
    }
}

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : PORT;
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { std::cerr << "Erreur socket\n"; return 1; }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(port);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Erreur bind\n"; return 1;
    }

    listen(srv, 20);

    std::cout << "--- SERVEUR DEVINETTE ---\n";
    std::cout << "Ouvert sur http://[VOTRE_IP]:" << port << "\n";
    std::cout << "En attente de connexions...\n\n";

    // un thread par visiteur, comme ça personne n'attend les autres
    while (true) {
        sockaddr_in ca{};
        socklen_t cl = sizeof(ca);
        int fd = accept(srv, (sockaddr*)&ca, &cl);
        if (fd < 0) continue;
        std::string ip = inet_ntoa(ca.sin_addr);
        std::thread(gerer_client, fd, ip).detach();
    }

    return 0;
}
