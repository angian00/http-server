//socket impl code from https://learn.microsoft.com/en-us/windows/win32/winsock/complete-server-code

//#undef UNICODE
#define WIN32_LEAN_AND_MEAN

#include "socket_server.hpp"

#include <stdbool.h>
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>

// Need to link with Ws2_32.lib
#pragma comment (lib, "Ws2_32.lib")
// #pragma comment (lib, "Mswsock.lib")

#define DEFAULT_BUFLEN 512


#include "http_parser.hpp"


DWORD socket_handle(LPVOID lpParam);


int socket_server(const char* port)
{
    WSADATA wsaData;
    int iResult;

    SOCKET listenSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;

    struct addrinfo *result = NULL;
    struct addrinfo hints;
    
    // Initialize Winsock
    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed with error: %d\n", iResult);
        return 1;
    }

    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    // Resolve the server address and port
    iResult = getaddrinfo(NULL, port, &hints, &result);
    if ( iResult != 0 ) {
        fprintf(stderr, "!! getaddrinfo failed with error: %d\n", iResult);
        WSACleanup();
        return 1;
    }

    // Create a SOCKET for the server to listen for client connections.
    listenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (listenSocket == INVALID_SOCKET) {
        fprintf(stderr, "!! socket failed with error: %ld\n", WSAGetLastError());
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }

    // Setup the TCP listening socket
    iResult = bind(listenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        fprintf(stderr, "!! bind failed with error: %d\n", WSAGetLastError());
        freeaddrinfo(result);
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    freeaddrinfo(result);
    printf("Bound to listen socket\n");


    iResult = listen(listenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        fprintf(stderr, "!! listen failed with error: %d\n", WSAGetLastError());
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    printf("Listening to port %s\n", port);

    while (true)
    {
        clientSocket = accept(listenSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) {
            fprintf(stderr, "!! accept failed with error: %d\n", WSAGetLastError());
            closesocket(listenSocket);
            return 1;
        }

        HANDLE thread = CreateThread(NULL, 0, socket_handle, &clientSocket, 0, NULL);
        Sleep(10); //needed to avoid weird race conditions on socket accept
    }

    return 0;
}

DWORD socket_handle(LPVOID lpParam)
{
    int iResult;
    char recvbuf[DEFAULT_BUFLEN];
    int recvbuflen = DEFAULT_BUFLEN;

    SOCKET clientSocket = *(SOCKET*)lpParam;
    printf("Accepted client connection on client socket # %lld\n", clientSocket);
    HttpParser httpParser(clientSocket);

    do {
        iResult = recv(clientSocket, recvbuf, recvbuflen, 0);
        if (iResult > 0) {
            httpParser.onDataReceived(recvbuf, iResult);
        }
        else if (iResult == 0)
            printf("Connection closing\n");
        else  {
            fprintf(stderr, "!! recv failed with error: %d\n", WSAGetLastError());
            closesocket(clientSocket);
            return 1;
        }

    } while (iResult > 0);


    iResult = shutdown(clientSocket, SD_SEND);
    if (iResult == SOCKET_ERROR) {
        fprintf(stderr, "!! shutdown failed with error: %d\n", WSAGetLastError());
        closesocket(clientSocket);
        return 1;
    }

    closesocket(clientSocket);
    return 0;
}


int socket_send(SOCKET clientSocket, const char* data, int n_data)
{
    int iSendResult = send(clientSocket, data, n_data, 0);
    if (iSendResult == SOCKET_ERROR) {
        fprintf(stderr, "!! send failed with error: %d\n", WSAGetLastError());
        //closesocket(clientSocket);
        //WSACleanup();
        return 1;
    }

    //printf("# %d bytes sent\n", iSendResult);
    return 0;
}

int socket_close(SOCKET clientSocket)
{
    closesocket(clientSocket);
    return 0;
}
