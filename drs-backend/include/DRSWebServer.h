#ifndef DRSWEBSERVER_H
#define DRSWEBSERVER_H

#include <string>
#include <thread>
#include <iostream>
#include <fstream>
#include <sstream>

class DRSServer;

class DRSWebServer
{
private:
    int port;
    DRSServer *drsServer;
    int serverSocket;
    bool running;

    void acceptConnections();
    void handleHttpRequest(int clientSocket);
    std::string readHttpRequest(int clientSocket);
    void sendHttpResponse(int clientSocket, int statusCode, const std::string &contentType, const std::string &body);
    std::string getFileContent(const std::string &filePath);
    std::string extractHostHeader(const std::string &request);
    std::string extractPath(const std::string &request);

public:
    DRSWebServer(int port, DRSServer *drsServer);
    ~DRSWebServer();

    bool start();
    void stop();
    void run();
};

#endif // DRSWEBSERVER_H
