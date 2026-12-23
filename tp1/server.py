"""TP 1 : le serveur tire un nombre R entre 0 et 100, le client doit le deviner.
Usage : python3 server.py [port]"""
import random
import socket
import sys

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 5000

with socket.create_server(("0.0.0.0", PORT)) as serveur:
    print(f"Serveur en attente d'un client sur le port {PORT}...")
    client, adresse = serveur.accept()
    with client:
        print(f"Client connecté depuis {adresse[0]}:{adresse[1]}")
        R = random.randint(0, 100)
        client.sendall("Choisis un nombre aléatoire compris entre 0 et 100 : ".encode())
        try:
            while True:
                donnees = client.recv(1024)
                if not donnees:  # le client a fermé la connexion
                    print("Client déconnecté.")
                    break
                try:
                    S = int(donnees.decode())
                except ValueError:  # texte, décimale ou octets illisibles
                    client.sendall("Veuillez entrer un nombre valide : ".encode())
                    continue
                if not 0 <= S <= 100:
                    client.sendall("Veuillez choisir un nombre entre 0 et 100 : ".encode())
                elif S > R:
                    client.sendall(b"Grand")
                elif S < R:
                    client.sendall(b"Petit")
                else:
                    client.sendall(b"Bravo")
                    print(f"Nombre trouvé : {R}")
                    break
        except ConnectionError:
            print("Connexion coupée par le client.")
