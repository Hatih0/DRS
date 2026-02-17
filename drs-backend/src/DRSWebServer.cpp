#include "DRSServer.h"
#include "DRSWebServer.h"
#include <iostream>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <sstream>
#include <cstring>
#include <sys/stat.h>

DRSWebServer::DRSWebServer(int port, DRSServer *drsServer)
    : port(port), drsServer(drsServer), running(false), serverSocket(-1)
{
}
DRSWebServer::~DRSWebServer()
{
    stop();
}

bool DRSWebServer::start()
{
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0)
    {
        std::cerr << "Failed to create server socket" << std::endl;
        return false;
    }

    int reuse = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse)) < 0)
    {
        std::cerr << "setsockopt failed" << std::endl;
        close(serverSocket);
        return false;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        std::cerr << "Failed to bind socket on port " << port << std::endl;
        std::cerr << "Note: Ports below 1024 require administrator priviléges" << std::endl;
        close(serverSocket);
        return false;
    }

    if (listen(serverSocket, 128) < 0)
    {
        std::cerr << "Failed to listen on socket" << std::endl;
        close(serverSocket);
        return false;
    }

    running = true;
    std::cout << "Web Server listening on port " << port << std::endl;
    return true;
}

void DRSWebServer::stop()
{
    running = false;
    if (serverSocket >= 0)
    {
        close(serverSocket);
        serverSocket = -1;
    }
}

void DRSWebServer::run()
{
    if (!start())
        return;

    acceptConnections();
}

void DRSWebServer::acceptConnections()
{
    while (running)
    {
        sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);

        int clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen);
        if (clientSocket < 0)
        {
            if (running)
                std::cerr << "Failed to accept client connection" << std::endl;
            continue;
        }

        // Timeout de 5 secondes pour les connexions clients
        struct timeval tv;
        tv.tv_sec = 5;
        tv.tv_usec = 0;
        setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

        std::thread clientThread([this, clientSocket]()
                                 {
            handleHttpRequest(clientSocket);
            close(clientSocket); });
        clientThread.detach();
    }
}

void DRSWebServer::handleHttpRequest(int clientSocket)
{
    std::string request = readHttpRequest(clientSocket);
    if (request.empty())
    {
        sendHttpResponse(clientSocket, 400, "text/plain", "Bad Request");
        return;
    }

    std::string host = extractHostHeader(request);
    if (host.empty())
    {
        sendHttpResponse(clientSocket, 400, "text/plain", "Missing Host header");
        return;
    }

    // Retirer le port du host header (ex: www.alan.gg:8888 -> www.alan.gg)
    size_t colonPos = host.find(':');
    if (colonPos != std::string::npos)
    {
        host = host.substr(0, colonPos);
    }

    // Extraire la zone à partir du host
    // www.alan.gg -> alan.gg
    std::string zone;
    size_t lastDot = host.rfind('.');
    if (lastDot != std::string::npos)
    {
        size_t secondLastDot = host.rfind('.', lastDot - 1);
        if (secondLastDot != std::string::npos)
        {
            zone = host.substr(secondLastDot + 1);
        }
        else
        {
            zone = host;
        }
    }
    else
    {
        zone = host;
    }

    std::cout << "Web Request: Host=" << host << " Zone=" << zone << std::endl;

    // ========== Load Balancer: choisir le serveur backend ==========
    bool serveLocally = true;  // Par défaut servir localement
    if (drsServer->isLoadBalancingEnabled())
    {
        std::string clientIP = "127.0.0.1";
        BackendServer *selectedServer = drsServer->loadBalancer->selectServer(clientIP);
        
        if (!selectedServer || !selectedServer->isHealthy)
        {
            // Aucun serveur healthy -> servir localement quand même
            std::cout << "Load Balancer: No healthy server, serving locally" << std::endl;
        }
        else
        {
            std::cout << "Load Balancer: Selected " 
                      << selectedServer->host << ":" << selectedServer->port << std::endl;

            // Détecter si le serveur sélectionné est local
            std::string localIP = "192.168.193.166";
            if (selectedServer->host == localIP || selectedServer->host == "127.0.0.1")
            {
                // C'est nous! Servir localement
                std::cout << "Load Balancer: Local server selected, serving locally" << std::endl;
                drsServer->loadBalancer->updateServerStats(selectedServer->host, selectedServer->port, true);
                serveLocally = true;
            }
            else
            {
                // Serveur distant -> forwarder la requête
                std::cout << "Load Balancer: Forwarding to remote " 
                          << selectedServer->host << ":" << selectedServer->port << std::endl;

                int backendSocket = socket(AF_INET, SOCK_STREAM, 0);
                if (backendSocket < 0)
                {
                    drsServer->loadBalancer->updateServerStats(selectedServer->host, selectedServer->port, false);
                    // Fallback: servir localement
                    serveLocally = true;
                }
                else
                {
                    // Timeout de 3 secondes
                    struct timeval timeout;
                    timeout.tv_sec = 3;
                    timeout.tv_usec = 0;
                    setsockopt(backendSocket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
                    setsockopt(backendSocket, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

                    struct sockaddr_in backendAddr;
                    backendAddr.sin_family = AF_INET;
                    backendAddr.sin_port = htons(selectedServer->port);
                    inet_pton(AF_INET, selectedServer->host.c_str(), &backendAddr.sin_addr);

                    if (connect(backendSocket, (struct sockaddr *)&backendAddr, sizeof(backendAddr)) < 0)
                    {
                        close(backendSocket);
                        drsServer->loadBalancer->updateServerStats(selectedServer->host, selectedServer->port, false);
                        // Fallback: servir localement
                        std::cout << "Load Balancer: Remote server unreachable, serving locally" << std::endl;
                        serveLocally = true;
                    }
                    else
                    {
                        // Envoyer la requête au backend distant
                        send(backendSocket, request.c_str(), request.length(), 0);

                        // Recevoir la réponse
                        std::string response;
                        char buffer[4096];
                        ssize_t bytesReceived;
                        while ((bytesReceived = recv(backendSocket, buffer, sizeof(buffer), 0)) > 0)
                        {
                            response.append(buffer, bytesReceived);
                        }
                        close(backendSocket);

                        if (!response.empty())
                        {
                            send(clientSocket, response.c_str(), response.length(), 0);
                            drsServer->loadBalancer->updateServerStats(selectedServer->host, selectedServer->port, true);
                            return;  // Réponse envoyée, on a fini
                        }
                        else
                        {
                            drsServer->loadBalancer->updateServerStats(selectedServer->host, selectedServer->port, false);
                            std::cout << "Load Balancer: Empty response from remote, serving locally" << std::endl;
                            serveLocally = true;
                        }
                    }
                }
            }
        }
    }

    // ========== Servir les fichiers localement basé sur le webPath du JSON ==========
    std::string requestPath = extractPath(request);
    if (requestPath.empty())
        requestPath = "/";

    std::string fullPath;

    // 1) D'abord chercher le webPath configuré dans drs_data.json
    std::string webPath = drsServer->getWebPath(zone);
    if (!webPath.empty())
    {
        fullPath = webPath;
        if (fullPath.back() != '/')
            fullPath += '/';
        if (requestPath == "/")
            fullPath += "index.html";
        else
            fullPath += requestPath.substr(1);

        std::cout << "Using webPath from config: " << fullPath << std::endl;
    }
    else
    {
        // 2) Sinon chercher dans webroot/<zone>/
        std::string webrootBase = "../../webroot/";
        struct stat webrootStat;
        if (stat(webrootBase.c_str(), &webrootStat) != 0)
        {
            webrootBase = "../webroot/";
            if (stat(webrootBase.c_str(), &webrootStat) != 0)
            {
                webrootBase = "webroot/";
            }
        }

        fullPath = webrootBase + zone + "/";
        if (requestPath == "/")
            fullPath += "index.html";
        else
            fullPath += requestPath.substr(1);
    }

    // Normaliser le chemin
    for (char &c : fullPath)
    {
        if (c == '\\')
            c = '/';
    }

    struct stat fileStat;
    if (stat(fullPath.c_str(), &fileStat) != 0)
    {
        std::string errorMsg = "<html><body style='font-family:Arial;text-align:center;margin-top:100px;'>"
            "<h1>404 - Site non trouvé</h1>"
            "<p>Le domaine <strong>" + host + "</strong> (zone: " + zone + ") n'a pas de contenu configuré.</p>"
            "<p>Chemin cherché: <code>" + fullPath + "</code></p>"
            "<p>Configurez le webPath dans la zone ou créez le fichier.</p>"
            "<hr><small>DRS Web Server</small></body></html>";
        sendHttpResponse(clientSocket, 404, "text/html", errorMsg);
        return;
    }

    std::cout << "Serving file: " << fullPath << std::endl;

    std::string content = getFileContent(fullPath);
    if (content.empty() && fileStat.st_size > 0)
    {
        sendHttpResponse(clientSocket, 500, "text/plain", "Failed to read file");
        return;
    }

    std::string contentType = "text/plain";
    if (fullPath.find(".html") != std::string::npos)
        contentType = "text/html";
    else if (fullPath.find(".css") != std::string::npos)
        contentType = "text/css";
    else if (fullPath.find(".js") != std::string::npos)
        contentType = "application/javascript";
    else if (fullPath.find(".jpg") != std::string::npos || fullPath.find(".jpeg") != std::string::npos)
        contentType = "image/jpeg";
    else if (fullPath.find(".png") != std::string::npos)
        contentType = "image/png";
    else if (fullPath.find(".gif") != std::string::npos)
        contentType = "image/gif";
    else if (fullPath.find(".svg") != std::string::npos)
        contentType = "image/svg+xml";
    else if (fullPath.find(".ico") != std::string::npos)
        contentType = "image/x-icon";
    else if (fullPath.find(".json") != std::string::npos)
        contentType = "application/json";

    sendHttpResponse(clientSocket, 200, contentType, content);
}

std::string DRSWebServer::readHttpRequest(int clientSocket)
{
    char buffer[4096] = {0};
    ssize_t bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived <= 0)
        return "";

    return std::string(buffer, bytesReceived);
}

void DRSWebServer::sendHttpResponse(int clientSocket, int statusCode, const std::string &contentType, const std::string &body)
{
    std::string statusText;
    switch (statusCode)
    {
    case 200:
        statusText = "OK";
        break;
    case 400:
        statusText = "Bad Request";
        break;
    case 404:
        statusText = "Not Found";
        break;
    case 500:
        statusText = "Internal Server Error";
        break;
    default:
        statusText = "Unknown";
    }

    std::stringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    response << "Content-Type: " << contentType << "\r\n";
    response << "Content-Length: " << body.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << body;

    std::string responseStr = response.str();
    send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
}

std::string DRSWebServer::getFileContent(const std::string &filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
        return "";

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::string DRSWebServer::extractHostHeader(const std::string &request)
{
    const char *hostKey = "Host: ";
    size_t hostPos = request.find(hostKey);
    if (hostPos == std::string::npos)
        return "";

    size_t startPos = hostPos + strlen(hostKey);
    size_t endPos = request.find("\r\n", startPos);
    if (endPos == std::string::npos)
        endPos = request.find("\n", startPos);

    if (endPos != std::string::npos)
        return request.substr(startPos, endPos - startPos);

    return "";
}

std::string DRSWebServer::extractPath(const std::string &request)
{
    size_t getPos = request.find("GET ");
    if (getPos == std::string::npos)
        return "/";

    size_t startPos = getPos + 4;
    size_t endPos = request.find(" ", startPos);
    if (endPos == std::string::npos)
        return "/";

    return request.substr(startPos, endPos - startPos);
}
