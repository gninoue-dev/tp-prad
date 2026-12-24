# Pour lancer : python3 client.py [adresse du serveur] [port]
import socket
import sys
import tkinter as tk
from tkinter import messagebox
import threading

# sans argument, on se connecte à notre propre PC
HOST = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 5000

client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    # si le serveur n'est pas lancé, ça s'arrête ici
    client.connect((HOST, PORT))
except Exception as e:
    print("Erreur :", e)
    sys.exit(1)

tentatives_count = 0

# les couleurs de la fenêtre, regroupées pour pouvoir les changer facilement
BG     = "#0d0d0f"
ACCENT = "#4f8ef7"
TEXT   = "#f0f0f5"
MUTED  = "#6b6b80"

app = tk.Tk()
app.title("Devinette")
app.configure(bg=BG)
app.resizable(True, True)

# on centre la fenêtre sur l'écran
sw = app.winfo_screenwidth()
sh = app.winfo_screenheight()
w  = min(400, sw)
h  = min(500, sh)
app.geometry(f"{w}x{h}+{(sw-w)//2}+0")

tk.Label(app, text="DEVINETTE", font=("Courier", 22, "bold"),
         bg=BG, fg=TEXT).pack(pady=(30, 4))

# le serveur parle en premier : il envoie la règle du jeu
message_initial = client.recv(1024).decode()
tk.Label(app, text=message_initial, font=("Courier", 11),
         bg=BG, fg=MUTED, wraplength=w-40).pack(pady=(0, 20))

# la case où le joueur écrit son nombre
entree = tk.Entry(app, font=("Courier", 20, "bold"),
                  bg="#16161a", fg=TEXT, insertbackground=ACCENT,
                  relief="flat", justify="center", bd=10)
entree.pack(fill="x", padx=40)
entree.focus()

tentatives_label = tk.Label(app, text="Tentatives : 0",
                             font=("Courier", 11), bg=BG, fg=MUTED)
tentatives_label.pack(pady=(14, 0))

# c'est ici qu'on affiche « plus grand », « plus petit » ou « gagné »
reponse_label = tk.Label(app, text="---", font=("Courier", 28, "bold"),
                          bg=BG, fg=TEXT)
reponse_label.pack(pady=20)

# Ce code permet d'envoyer le nombre du joueur au serveur
def envoyer():
    global tentatives_count
    nombre = entree.get().strip()
    if not nombre:
        return
    try:
        # si ce n'est pas un nombre on part dans le except
        int(nombre)
    except ValueError:
        messagebox.showerror("Erreur", "Entrez un nombre valide.")
        return

    # le temps d'avoir la réponse, on empêche de cliquer deux fois
    bouton.configure(state="disabled")

    # la fenêtre se figeait pendant l'attente, du coup on a utilisé un thread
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
        # tkinter n'accepte pas qu'un autre thread touche à la fenêtre, du coup on lui passe la réponse avec after
        app.after(0, lambda: afficher(reponse.strip()))

    threading.Thread(target=communication, daemon=True).start()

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

bouton = tk.Button(app, text="ENVOYER", font=("Courier", 13, "bold"),
                   bg=ACCENT, fg=TEXT, activebackground="#3a6fd8",
                   relief="flat", bd=0, padx=20, pady=12,
                   cursor="hand2", command=envoyer)
bouton.pack(fill="x", padx=40)

# la touche Entrée fait pareil que le bouton
app.bind("<Return>", lambda e: envoyer())
app.mainloop()
