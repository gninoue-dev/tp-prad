#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <stdexcept>

#ifdef _WIN32  //compilateur
    #include <winsock2.h>
    #include <ws2tcpip.h>  // winsock pour windows
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h> // posix pour linux
    #include <arpa/inet.h>
    #include <unistd.h>
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR   -1
    typedef int SOCKET;
    #define closesocket close
#endif

#define PORT 5000
#define BUFFER_SIZE 1024

void send_msg(SOCKET sock, const std::string& msg) {
#ifdef _WIN32
    send(sock, msg.c_str(), (int)msg.size(), 0);
#else
    send(sock, msg.c_str(), msg.size(), MSG_NOSIGNAL); // si le client part, le serveur ne doit pas s'arreter avec lui
#endif
}

std::string recv_msg(SOCKET sock) {
    char buf[BUFFER_SIZE] = {};
    int n = recv(sock, buf, BUFFER_SIZE - 1, 0);
    if (n <= 0) return "";
    return std::string(buf, n);
}

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : PORT;
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    srand((unsigned)time(nullptr));// sinon on aurait le meme nombre a chaque lancement 
    int R = rand() % 101; // le nombre a deviner, entre 0 et 100

    SOCKET server_sock = socket(AF_INET, SOCK_STREAM, 0); // cree la socket du serveur
    if (server_sock == INVALID_SOCKET) {
        std::cerr << "Erreur creation socket\n";
        return 1;
    }

    // sans ca il fallait attendre un moment avant de pouvoir relancer le serveur
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;   // definit l'adresse 
    addr.sin_port        = htons(port);

    if (bind(server_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Erreur bind\n";
        closesocket(server_sock);
        return 1;
    }

    listen(server_sock, 1);
    std::cout << "Serveur en attente d'un client...\n";

    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    SOCKET client_sock = accept(server_sock, (sockaddr*)&client_addr, &client_len);
    if (client_sock == INVALID_SOCKET) {
        std::cerr << "Erreur accept\n";
        closesocket(server_sock);
        return 1;
    }

    std::cout << "Client connecte depuis "
              << inet_ntoa(client_addr.sin_addr) << ":"
              << ntohs(client_addr.sin_port) << "\n";

    send_msg(client_sock, "Choisis un nombre aléatoire compris entre 0 et 100 : ");

    while (true) {
        std::string data = recv_msg(client_sock);
        if (data.empty()) break; // client deconnecte

        // on enleve les espaces et les retours a la ligne a la fin
        while (!data.empty() && (data.back() == '\n' || data.back() == '\r' || data.back() == ' '))
            data.pop_back();

        int S = 0;
        bool valid = true;
        try {
            size_t pos = 0;
            S = std::stoi(data, &pos);
            if (pos != data.size()) valid = false; // il y a autre chose apres le nombre, on refuse
        } catch (...) {
            valid = false;
        }

        if (!valid) {
            send_msg(client_sock, "Veuillez entrer un nombre valide: ");
            continue;
        }

        if (S < 0 || S > 100) {
            send_msg(client_sock, "Veuillez choisir un nombre entre 0 et 100: ");
            continue;
        }

        if (S > R) {
            send_msg(client_sock, "Grand");
        } else if (S < R) {
            send_msg(client_sock, "Petit");
        } else {
            send_msg(client_sock, "Bravo");
            break;
        }
    }

    closesocket(client_sock);
    closesocket(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
