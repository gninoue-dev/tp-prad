# Usage : python3 client.py [adresse du serveur] [port]
# importation des modules nécessaires
import socket
import sys
import tkinter as tk
from tkinter import messagebox
import threading

# configuration du serveur
HOST = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 5000

# création de la socket client
client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    # tentative de connexion au serveur
    client.connect((HOST, PORT))
except Exception as e:
    print("Erreur :", e)
    sys.exit(1)

# initialisation du compteur de tentatives
tentatives_count = 0

# définition des couleurs de l'interface
BG     = "#0d0d0f"
ACCENT = "#4f8ef7"
TEXT   = "#f0f0f5"
MUTED  = "#6b6b80"

# création de la fenêtre principale
app = tk.Tk()
app.title("Devinette")
app.configure(bg=BG)
app.resizable(True, True)

# configuration de la taille de la fenêtre
sw = app.winfo_screenwidth()
sh = app.winfo_screenheight()
w  = min(400, sw)
h  = min(500, sh)
app.geometry(f"{w}x{h}+{(sw-w)//2}+0")

# création du titre
tk.Label(app, text="DEVINETTE", font=("Courier", 22, "bold"),
         bg=BG, fg=TEXT).pack(pady=(30, 4))

# réception du message initial du serveur
message_initial = client.recv(1024).decode()
tk.Label(app, text=message_initial, font=("Courier", 11),
         bg=BG, fg=MUTED, wraplength=w-40).pack(pady=(0, 20))

# création du champ d'entrée pour la réponse de l'utilisateur
entree = tk.Entry(app, font=("Courier", 20, "bold"),
                  bg="#16161a", fg=TEXT, insertbackground=ACCENT,
                  relief="flat", justify="center", bd=10)
entree.pack(fill="x", padx=40)
entree.focus()

# affichage du nombre de tentatives
tentatives_label = tk.Label(app, text="Tentatives : 0",
                             font=("Courier", 11), bg=BG, fg=MUTED)
tentatives_label.pack(pady=(14, 0))

# affichage de la réponse du serveur
reponse_label = tk.Label(app, text="---", font=("Courier", 28, "bold"),
                          bg=BG, fg=TEXT)
reponse_label.pack(pady=20)

# fonction d'envoi de message au serveur
def envoyer():
    global tentatives_count
    # récupération de la réponse de l'utilisateur
    nombre = entree.get().strip()
    if not nombre:
        return
    try:
        # vérification que l'entrée est un nombre
        int(nombre)
    except ValueError:
        messagebox.showerror("Erreur", "Entrez un nombre valide.")
        return

    # désactivation du bouton d'envoi pendant la communication
    bouton.configure(state="disabled")

    # communication dans un thread séparé, pour ne pas figer la fenêtre
    def communication():
        try:
            client.sendall(nombre.encode())
            reponse = client.recv(1024).decode()
            if not reponse:
                raise ConnectionError("Le serveur a fermé la connexion.")
        except (OSError, ConnectionError) as e:
            erreur = str(e)
            app.after(0, lambda: messagebox.showerror("Erreur réseau", erreur))
            return
        # tkinter ne se modifie que depuis le thread principal : on lui passe la réponse
        app.after(0, lambda: afficher(reponse.strip()))

    threading.Thread(target=communication, daemon=True).start()

# affichage de la réponse du serveur
def afficher(reponse):
    global tentatives_count
    if reponse in ("Grand", "Petit", "Bravo"):
        tentatives_count += 1  # un nombre refusé ne compte pas
        tentatives_label.configure(text=f"Tentatives : {tentatives_count}")
        reponse_label.configure(text=reponse.upper(), font=("Courier", 28, "bold"))
    else:
        reponse_label.configure(text=reponse, font=("Courier", 12), wraplength=w-40)
    entree.delete(0, "end")
    bouton.configure(state="normal")
    if reponse == "Bravo":
        messagebox.showinfo("Victoire", f"Trouvé en {tentatives_count} tentative(s).")
        client.close()
        app.destroy()

# création du bouton d'envoi
bouton = tk.Button(app, text="ENVOYER", font=("Courier", 13, "bold"),
                   bg=ACCENT, fg=TEXT, activebackground="#3a6fd8",
                   relief="flat", bd=0, padx=20, pady=12,
                   cursor="hand2", command=envoyer)
bouton.pack(fill="x", padx=40)

# binding de la touche Entrée pour envoyer le message
app.bind("<Return>", lambda e: envoyer())
# démarrage de la boucle principale de l'interface
app.mainloop()
