#pragma once

#include "socket_server.hpp"


typedef enum 
{
    PARSE_REQUEST_LINE,
    PARSE_HEADERS,
} ParseState;


static const int MAX_RECEIVED_DATA = 1000000;


class HttpParser
{
    public:
        HttpParser(SOCKET socket);

        void onDataReceived(char* data, int nData);
    
    private:
        void parseReceived();
        void parseRequestLine(char* line, int lineLen);
        void parseHeader(char* line, int lineLen);
        void processRequest();
        void sendResponse(const char* respMsg);

        void sendDummyResponse();


        SOCKET m_socket;
        char m_receiveBuffer[MAX_RECEIVED_DATA];
        int m_receivePos;

        ParseState m_parseState;
        int m_parsePos;

        
        const char* m_reqMethod = NULL;
        const char* m_reqUrl = NULL;

        const char* m_wwwRoot;
};

