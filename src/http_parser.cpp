#include "http_parser.hpp"

#include <cstdio>
#include <cstring>
#include <cassert>
#include <cstdbool>

#ifdef WIN32
#include <io.h>
#define F_OK 0
#define access _access
#else
#include <unistd.h>
#endif



static const char METHOD_NOT_ALLOWED[] = "HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 0\r\n\r\n";
static const char PAGE_NOT_FOUND[] = "HTTP/1.1 404 Page Not Found\r\n\r\n<html><body><h1>Page Not Found</h1><p>HTTP status code: 404</p></body></html>";
static const char RESP_OK[] = "HTTP/1.1 200 OK\r\n";
static const char DUMMY_200[] = "HTTP/1.1 200 OK\r\n\r\n<html><body><h1>Salve, mondo http server!</h1><p>Eccoci qui</p></body></html>\r\n\r\n";



HttpParser::HttpParser(SOCKET socket): m_socket(socket)
{
    memset(m_receiveBuffer, 0x00, MAX_RECEIVED_DATA);
    m_receivePos = 0;
    m_parsePos = 0;
    m_parseState = PARSE_REQUEST_LINE;
    
    m_reqMethod = NULL;
    m_reqUrl = NULL;

    m_wwwRoot = getenv("WWW_ROOT");
    if (!m_wwwRoot)
        m_wwwRoot = "";
}


void HttpParser::onDataReceived(char* data, int n_data)
{
    printf("onDataReceived \n");
    printf("# %d bytes received\n", n_data);
    printf("%.*s\n", n_data, data);

    if (m_receivePos + n_data > MAX_RECEIVED_DATA)
    {
        printf("!! m_receiveBuffer overflow \n");
        return;
    }

    memcpy(m_receiveBuffer + m_receivePos, data, n_data);
    m_receivePos += n_data;
    parseReceived();

    // char* msg = "OK, I have received your data\n";
    // socket_send(socket, msg, (int)strlen(msg));
}


void HttpParser::parseReceived()
{
    char* eol = strstr(m_receiveBuffer + m_parsePos, "\r\n");
    while (eol)
    {

        char* line = m_receiveBuffer + m_parsePos;
        int lineLen = (int)(eol - m_receiveBuffer - m_parsePos);
        printf("got line: [%.*s]\n", lineLen, line);

        switch (m_parseState)
        {
            case PARSE_REQUEST_LINE:
                parseRequestLine(line, lineLen);
                break;

            case PARSE_HEADERS:
                parseHeader(line, lineLen);
                break;
            default:
                assert(false); //unreachable
        }

        m_parsePos += lineLen + 2;

        eol = strstr(m_receiveBuffer + m_parsePos, "\r\n");
    }
}

void HttpParser::parseRequestLine(char* line, int lineLen)
{
    printf("Received request line: [%.*s]\n", lineLen, line);

    int i_token = 0;

    char* start_token = line;
    while (true) {
        char* p = start_token;
        while (((*p) != ' ') && (p < line + lineLen))
            p++;
        if (p >= line + lineLen )
        {
            if (i_token != 2)
            {
                //TODO: malformed request line
                break;
            }

            m_parseState = PARSE_HEADERS;
            return;
        }
        *(p++) = 0x00;

        if (i_token == 0)
            m_reqMethod = start_token;
        else if (i_token == 1)
            m_reqUrl = start_token;

        i_token ++;
        start_token = p;
    }

    m_parseState = PARSE_HEADERS;

}

void HttpParser::parseHeader(char* line, int lineLen)
{
    if (lineLen == 0)
    {
        //dontProcessRequest();
        processRequest();
        return;
    }

    //printf("Received header: [%.*s]\n", lineLen, line);
    //TODO: do something with headers
}

void HttpParser::processRequest()
{
    printf("Processing HTTP request; m_reqMethod=[%s], m_reqUrl=[%s]\n", m_reqMethod, m_reqUrl);
    fflush(stdout);

    if (strcmp(m_reqMethod, "GET"))
    {
        sendResponse(METHOD_NOT_ALLOWED);
        return;
    }

    char file_path[200];
    sprintf(file_path, "%s%s", m_wwwRoot, m_reqUrl);
    printf("looking for file: [%s]\n", file_path);
    
    if (access(file_path, F_OK))
    {
        sendResponse(PAGE_NOT_FOUND);
        return;
    }

    socket_send(m_socket, RESP_OK, (int)strlen(RESP_OK));

    FILE* f = fopen(file_path, "rb");
    fseek(f, 0L, SEEK_END);
    int file_size = ftell(f);
    rewind(f);
    
    char resp_header[300];

    const char* content_type;
    char* file_ext = file_path + strlen(file_path) - 4;
    if (!strcmp(file_ext, "html"))
        content_type = "text/html";
    else if (!strcmp(file_ext, ".jpg"))
        content_type = "Content-Type: image/jpeg";
    else
        content_type = "application/octet-stream";

    sprintf(resp_header, "Content-Type: %s\r\n", content_type);
    socket_send(m_socket, resp_header, (int)strlen(resp_header));

    sprintf(resp_header, "Content-Length: %d\r\n", file_size);
    socket_send(m_socket, resp_header, (int)strlen(resp_header));

    sprintf(resp_header, "\r\n");
    socket_send(m_socket, resp_header, (int)strlen(resp_header));

    #define FILE_BUFFER_SIZE (1024)
    char file_buffer[FILE_BUFFER_SIZE];
    int n_read;
    while (n_read = (int)fread(file_buffer, 1, FILE_BUFFER_SIZE, f))
    {
        //printf("Sending #%d bytes\n", n_read);
        socket_send(m_socket, file_buffer, n_read);
    }

    printf("Served url [%s]\n", m_reqUrl);
    Sleep(100); //wait for data to be sent beofre closing
    socket_close(m_socket);
}


void HttpParser::sendResponse(const char* resp_msg)
{
    socket_send(m_socket, resp_msg, (int)strlen(resp_msg));
    socket_close(m_socket);
}

