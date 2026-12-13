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

    char hostName[BUFFERSIZE];
    int port;

    // Lettura da tastiera di host e porta del server
    printf("Inserisci il nome dell'host del server: ");
    scanf("%s", hostName);
    printf("Inserisci il numero di porta del server: ");
    scanf("%d", &port);
    getchar(); // Pulisce il carattere '\n' rimasto nel buffer

    // Risoluzione del nome host
    struct hostent *host = gethostbyname(hostName);
    if (host == NULL) {
        printf("Errore: host non trovato.\n");
        clearwinsock();
        return -1;
    }
    struct in_addr *ina = (struct in_addr *)host->h_addr_list[0];

    // Creazione della socket UDP
    int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        printf("Errore nella creazione della socket.\n");
        clearwinsock();
        return -1;
    }

    // Configurazione dell'indirizzo del server
    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(port);
    servAddr.sin_addr = *ina;

    struct sockaddr_in fromAddr;
    socklen_t fromSize = sizeof(fromAddr);
    char sendBuffer[BUFFERSIZE];
    char recvBuffer[BUFFERSIZE];
    int respLen;

    // Invio messaggio iniziale al server
    char *initMsg = "Ciao Server,";
    int msgLen = strlen(initMsg);
    if (sendto(sock, initMsg, msgLen, 0, (struct sockaddr *)&servAddr, sizeof(servAddr)) != msgLen) {
        printf("Errore nell'invio del messaggio iniziale.\n");
        closesocket(sock);
        clearwinsock();
        return -1;
    }

    // Ricezione e stampa della risposta "OK" dal server
    respLen = recvfrom(sock, recvBuffer, BUFFERSIZE - 1, 0, (struct sockaddr *)&fromAddr, &fromSize);
    if (respLen < 0) {
        printf("Errore nella ricezione della risposta.\n");
        closesocket(sock);
        clearwinsock();
        return -1;
    }
    recvBuffer[respLen] = '\0';
    printf("Risposta dal server: %s\n", recvBuffer);

    // Ciclo di lettura e invio stringhe finche' non viene inserita la stringa vuota
    while (1) {
        printf("\nInserisci una stringa alfanumerica (solo INVIO per uscire): ");
        if (fgets(sendBuffer, BUFFERSIZE, stdin) == NULL) {
            break;
        }

        // Rimuove il '\n' finale inserito da fgets
        int len = strlen(sendBuffer);
        if (len > 0 && sendBuffer[len - 1] == '\n') {
            sendBuffer[len - 1] = '\0';
            len--;
        }

        // Invia la stringa al server (anche se vuota, per avvisare della chiusura)
        if (sendto(sock, sendBuffer, len, 0, (struct sockaddr *)&servAddr, sizeof(servAddr)) != len) {
            printf("Errore nell'invio della stringa.\n");
            break;
        }

        // Se la stringa e' vuota, termina il client
        if (len == 0) {
            printf("Chiusura client.\n");
            break;
        }

        // Ricezione della stringa elaborata dal server
        fromSize = sizeof(fromAddr);
        respLen = recvfrom(sock, recvBuffer, BUFFERSIZE - 1, 0, (struct sockaddr *)&fromAddr, &fromSize);
        if (respLen < 0) {
            printf("Errore nella ricezione della stringa elaborata.\n");
            break;
        }
        recvBuffer[respLen] = '\0';

        // Visualizza solo le vocali maiuscole ricevute
        printf("Vocali maiuscole ricevute: ");
        for (int i = 0; i < respLen; i++) {
            if (recvBuffer[i] == 'A' || recvBuffer[i] == 'E' || recvBuffer[i] == 'I' || 
                recvBuffer[i] == 'O' || recvBuffer[i] == 'U') {
                printf("%c ", recvBuffer[i]);
            }
        }
        printf("\n");
    }

    closesocket(sock);
    clearwinsock();
    return 0;
}