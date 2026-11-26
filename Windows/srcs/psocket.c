#include <WinSock2.h>
#include <ws2tcpip.h>
#include <winhttp.h>
#include <stdio.h>
#include <Windows.h>

#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "User32.lib")
#pragma comment(lib, "winhttp.lib")

int psslend(char *dns, char *body) {

    HINTERNET hSession = WinHttpOpen(
        L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        NULL, NULL, 0
    );
    
    if (!hSession) {
        MessageBoxA(NULL, "Error WinHttpOpen", "Error", MB_OK);
        return 1;
    }
    
    wchar_t wDns[256];
    MultiByteToWideChar(CP_UTF8, 0, dns, -1, wDns, sizeof(wDns) / sizeof(wchar_t));
    
    HINTERNET hConnect = WinHttpConnect(
        hSession,
        wDns,
        INTERNET_DEFAULT_HTTPS_PORT,  // 443
        0
    );
    
    if (!hConnect) {
        char msg[256];
        snprintf(msg, sizeof(msg), "Error WinHttpConnect: %s", dns);
        MessageBoxA(NULL, msg, "Error", MB_OK);
        WinHttpCloseHandle(hSession);
        return 1;
    }
    

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"POST",
        L"/peticion.php", 
        NULL, NULL, NULL,
        WINHTTP_FLAG_SECURE 
    );
    
    if (!hRequest) {
        MessageBoxA(NULL, "Error WinHttpOpenRequest", "Error", MB_OK);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return 1;
    }
    
    DWORD dwOption = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &dwOption, sizeof(dwOption));
    

    DWORD flags = SECURITY_FLAG_IGNORE_UNKNOWN_CA | 
                  SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
                  SECURITY_FLAG_IGNORE_CERT_DATE_INVALID;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_SECURITY_FLAGS, &flags, sizeof(flags));
    
    wchar_t headers[1024];
    swprintf(headers, sizeof(headers)/sizeof(wchar_t),
        L"Host: %S\r\n"  
        L"Content-Type: application/x-www-form-urlencoded\r\n"
        L"Content-Length: %zu\r\n"
        L"User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36\r\n"
        L"Connection: close\r\n",
        dns,  // 
        strlen(body)
    );
    

    if (!WinHttpSendRequest(hRequest, headers, wcslen(headers), 
                            (LPVOID)body, strlen(body), strlen(body), 0)) {
        MessageBoxA(NULL, "Error WinHttpSendRequest", "Error", MB_OK);
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return 1;
    }
    
  
    if (!WinHttpReceiveResponse(hRequest, NULL)) {
        MessageBoxA(NULL, "Error WinHttpReceiveResponse", "Error", MB_OK);
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return 1;
    }
    

    char buffer[8192] = {0};
    DWORD bytesLeidos = 0;
    DWORD totalBytes = 0;
    
    while (WinHttpReadData(hRequest, buffer + totalBytes, 
                          sizeof(buffer) - totalBytes - 1, &bytesLeidos) && bytesLeidos > 0) {
        totalBytes += bytesLeidos;
        if (totalBytes >= sizeof(buffer) - 1) break;
    }
    buffer[totalBytes] = '\0';
    

    MessageBoxA(NULL, buffer, "Respuesta HTTPS (WinHTTP)", MB_OK);
    
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    
    return 0;
}

char *psslget(char *dns, char *path, char *out, size_t out_size)
{
    HINTERNET hSession = WinHttpOpen(
        L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        NULL, NULL, 0
    );
    if (!hSession) return NULL;

    // Convertir dns a wchar_t
    wchar_t wDns[256];
    MultiByteToWideChar(CP_UTF8, 0, dns, -1, wDns, sizeof(wDns) / sizeof(wchar_t));


    wchar_t wPath[512];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wPath, sizeof(wPath) / sizeof(wchar_t));

    HINTERNET hConnect = WinHttpConnect(
        hSession,
        wDns,
        INTERNET_DEFAULT_HTTPS_PORT,  // 443
        0
    );
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"GET",       // ← GET
        wPath,        // ← path dinámico
        NULL, NULL, NULL,
        WINHTTP_FLAG_SECURE
    );
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }


    DWORD flags = SECURITY_FLAG_IGNORE_UNKNOWN_CA       |
                  SECURITY_FLAG_IGNORE_CERT_CN_INVALID  |
                  SECURITY_FLAG_IGNORE_CERT_DATE_INVALID;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_SECURITY_FLAGS, &flags, sizeof(flags));

    // Seguir redirecciones
    DWORD redirPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &redirPolicy, sizeof(redirPolicy));


    if (!WinHttpSendRequest(hRequest,
                            WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    if (!WinHttpReceiveResponse(hRequest, NULL)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    // Leer respuesta en bucle
    char buffer[8192] = {0};
    DWORD bytesRead = 0;
    DWORD total     = 0;

    while (WinHttpReadData(hRequest,
                           buffer + total,
                           sizeof(buffer) - total - 1,
                           &bytesRead) && bytesRead > 0) {
        total += bytesRead;
        if (total >= sizeof(buffer) - 1) break;
    }
    buffer[total] = '\0';

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    // Copiar al buffer del caller, no retornar stack local
    if (total > 0) {
        strncpy_s(out, out_size, buffer, _TRUNCATE);
        return out;
    }

    return NULL;
}
/*int websend(char *dns, char *body)
{

}*/

int psend(char *dns, char *body) 
{
	struct addrinfo hints;
	struct addrinfo* result = NULL;

	memset(&hints, 0, sizeof(hints));

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 1;

	struct sockaddr_in address;
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons (443);


	int r = getaddrinfo(dns, "80", &hints, &result);
	
	SOCKET cn = socket(
    result->ai_family,
    result->ai_socktype,
    result->ai_protocol
	);

	connect(cn, result->ai_addr, (int)result->ai_addrlen);

	if (cn == INVALID_SOCKET)
	{
    MessageBoxA(NULL, "Socket Error , 01", "Resultado", MB_OK);  // Connect Error
	}
	else
	{
	MessageBoxA(NULL, "Connect OK", "Resultado", MB_OK); // Connect Exit
	}

	char request[2048];

    snprintf(request, sizeof(request),
        "POST /peticion.php HTTP/1.1\r\n"
        "Host: %s\r\n"
        "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36\r\n"
        "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,image/apng,*/*;q=0.8\r\n"
        "Accept-Language: es-ES,es;q=0.9,en;q=0.8\r\n"
        "Accept-Encoding: identity\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "Content-Length: %zu\r\n"
        "Origin: https://%s\r\n"
        "Referer: https://%s/peticion.php\r\n"
        "Connection: close\r\n"
        "Upgrade-Insecure-Requests: 1\r\n"
        "Sec-Fetch-Dest: document\r\n"
        "Sec-Fetch-Mode: navigate\r\n"
        "Sec-Fetch-Site: same-origin\r\n"
        "Sec-Fetch-User: ?1\r\n"
        "Cache-Control: max-age=0\r\n"
        "\r\n"
        "%s",
        dns,
        strlen(body),
        dns,
        dns,
        body
    );
	//SEND A POST TO API
	int sent = send(
    	cn,
    	request,
    	(int)strlen(request),
    	0
	);
	char buffer[4096];

	    int received = recv(
        cn,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (received > 0)
    {
        buffer[received] = '\0';
		MessageBoxA(NULL,buffer,"TXT",MB_OK); //
    }
    return (0);
}

char *getdns(char *out, size_t out_size) 
{
    const char *host = "l3ts.infy.click";

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return NULL;

    struct addrinfo hints, *result = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;  
    hints.ai_protocol = IPPROTO_TCP;

    if (getaddrinfo(host, "80", &hints, &result) != 0) {
        WSACleanup();
        return NULL;
    }

    SOCKET cn = socket(result->ai_family,
                       result->ai_socktype,
                       result->ai_protocol);

    if (cn == INVALID_SOCKET) {
        freeaddrinfo(result);
        WSACleanup();
        return NULL;
    }

    if (connect(cn, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR) {
        closesocket(cn);
        freeaddrinfo(result);
        WSACleanup();
        return NULL;
    }

    const char *request =
        "GET /dns.txt HTTP/1.1\r\n"
        "Host: l3ts.infy.click\r\n"
        "Connection: close\r\n"
        "\r\n";

    if (send(cn, request, (int)strlen(request), 0) == SOCKET_ERROR) {
        closesocket(cn);
        freeaddrinfo(result);
        WSACleanup();
        return NULL;
    }

    char buffer[4096];
    int  total = 0, received;

    while ((received = recv(cn, buffer + total,
                            sizeof(buffer) - 1 - total, 0)) > 0)
        total += received;

    buffer[total] = '\0';

    closesocket(cn);      
    freeaddrinfo(result);
    WSACleanup();

    char *body = strstr(buffer, "\r\n\r\n");
    if (body != NULL) {
        body += 4;
        strncpy_s(out, out_size, body, _TRUNCATE); // 
        return out;  
    }

    return NULL;

}