/*
Progettare ed implementare (scrivendo codice portabile) un’applicazione UDP client/server
conforme al seguente protocollo:

Il client legge da tastiera il nome dell’host e il numero di porta da utilizzare per contattare il Server
1) Il client contatta il server (inviando un messaggio iniziale a piacere)
2) Il server visualizza sullo std output il messaggio ricevuto insieme al nome dell’host del
client che l’ha appena contattato. (Esempio: “MSG ricevuto dal client con nomehost:
nomepc”)
3) Il server invia al client la stringa "OK".
4) Il client riceve la stringa “OK” e la visualizza sullo std output.
5) Il client legge una stringa di caratteri alfanumerici dallo std input e la invia al server.
6) Il server riceve la stringa e converte in MAIUSCOLO ogni vocale presente nella stringa
ricevuta; dopodiché, invia la stringa manipolata allo stesso client dal quale l’ha appena
ricevuta.
7) Il client visualizza sullo std output ogni vocale maiuscola ricevuta dal server.
8) Il client continua a inviare stringa al server (torna al punto 6) finché l’utente non inserisce la
stringa vuota, nel qual caso il client termina.
9) Il server rimane in attesa di ricevere altri pacchetti.
*/

#if defined _WIN32
#include <winsock.h>
typedef int socklen_t;
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define PORT 5194
#define BUFFERSIZE 512

void clearwinsock() {
#if defined _WIN32
    WSACleanup();
#endif
}

int main() {
#if defined _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("Errore in WSAStartup()\n");
        return -1;
    }
#endif

    // Creazione della socket UDP
    int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        printf("Errore nella creazione della socket.\n");
        clearwinsock();
        return -1;
    }

    // Configurazione indirizzo locale del server
    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(PORT);
    servAddr.sin_addr.s_addr = INADDR_ANY;

    // Associazione della socket alla porta (bind)
    if (bind(sock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        printf("Errore nella bind().\n");
        closesocket(sock);
        clearwinsock();
        return -1;
    }

    printf("Server UDP in ascolto sulla porta %d...\n", PORT);

    struct sockaddr_in clntAddr;
    socklen_t cliAddrLen;
    char buffer[BUFFERSIZE];
    int n;

    // Il server rimane sempre in ascolto di nuovi client
    while (1) {
        cliAddrLen = sizeof(clntAddr);

        // Ricezione del messaggio iniziale dal client
        n = recvfrom(sock, buffer, BUFFERSIZE - 1, 0, (struct sockaddr *)&clntAddr, &cliAddrLen);
        if (n < 0) {
            continue;
        }
        buffer[n] = '\0';

        // Ricava il nome dell'host del client e stampa il messaggio ricevuto
        struct hostent *h = gethostbyaddr((char *)&clntAddr.sin_addr, 4, AF_INET);
        char *nomeHost = (h != NULL) ? h->h_name : inet_ntoa(clntAddr.sin_addr);
        printf("%s ricevuto dal client con nomehost: %s\n", buffer, nomeHost);

        // Invia "OK" al client
        sendto(sock, "OK", 2, 0, (struct sockaddr *)&clntAddr, sizeof(clntAddr));

        // Ciclo di elaborazione delle stringhe per il client corrente
        while (1) {
            cliAddrLen = sizeof(clntAddr);
            n = recvfrom(sock, buffer, BUFFERSIZE - 1, 0, (struct sockaddr *)&clntAddr, &cliAddrLen);
            
            // Se n == 0 (stringa vuota) o errore, il client ha terminato
            if (n <= 0) {
                break;
            }
            buffer[n] = '\0';

            // Converte in maiuscolo solo le vocali minuscole
            for (int i = 0; i < n; i++) {
                if (buffer[i] == 'a' || buffer[i] == 'e' || buffer[i] == 'i' || 
                    buffer[i] == 'o' || buffer[i] == 'u') {
                    buffer[i] = toupper(buffer[i]);
                }
            }

            // Rinvia la stringa manipolata al client
            sendto(sock, buffer, n, 0, (struct sockaddr *)&clntAddr, sizeof(clntAddr));
        }
    }

    closesocket(sock);
    clearwinsock();
    return 0;
}