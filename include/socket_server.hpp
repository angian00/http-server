#pragma once

#include <winsock2.h>

int socket_server(const char* port);
int socket_send(SOCKET clientSocket, const char* data, int nData);
int socket_close(SOCKET clientSocket);
