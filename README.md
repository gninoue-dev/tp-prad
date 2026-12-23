# TP PRAD : le jeu de la devinette

Travaux pratiques de systèmes distribués, Licence 2, réalisés en binôme par **Gninoue Jean-Marc** et **Samouka Emmanuel**. Le serveur garde un nombre secret entre 0 et 100, le client propose, le serveur répond « Grand », « Petit » ou « Bravo ».

## TP 1 : un client, un serveur

Sockets TCP, avec le même protocole en C++ et en Python. Une saisie hors limites ou invalide est refusée sans arrêter la partie.

```bash
make
./tp1/serveur              # ou : python3 tp1/server.py
python3 tp1/client.py 127.0.0.1    # fenêtre tkinter ; mettre l'adresse du serveur
```

La fenêtre demande `tkinter` (`sudo apt install python3-tk` sous Ubuntu). Sans elle : `nc 127.0.0.1 5000`.

## TP 2 : plusieurs parties en même temps

Un joueur choisit le nombre, un autre le devine, depuis un navigateur ou un téléphone du même réseau. Le serveur C++ fait tout sans bibliothèque : page HTTP, poignée de main WebSocket (SHA-1 et Base64 écrits à la main), trames, salles et threads.

```bash
./tp2/serveur              # puis ouvrir http://adresse-du-serveur:5000 (Linux)
```

## Tests

`make test` joue de vraies parties contre les trois serveurs : saisies invalides, trames reçues octet par octet ou collées, dix parties simultanées, départ d'un joueur en pleine partie.
