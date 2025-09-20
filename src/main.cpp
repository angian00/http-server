#include <cstdio>

#include "socket_server.hpp"


int main(int argc, char** argv)
{
    printf("---- angian http server ----\n");
    
    const char* port = "8888";

    int res = socket_server(port);
    
    return res;
}
