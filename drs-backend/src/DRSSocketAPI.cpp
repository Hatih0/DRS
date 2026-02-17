#include "DRSServer.h"
#include <iostream>
#include <thread>
#include <sstream>
#include <algorithm>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

// Fonction utilitaire pour nettoyer une string des whitespaces
static std::string trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string DRSServer::processSocketCommand(const std::string &command)
{
    std::string cleanCommand = trim(command);
    std::stringstream ss(cleanCommand);
    std::string cmd;
    std::getline(ss, cmd, ':');
    cmd = trim(cmd);

    if (cmd == "CREATE_ZONE")
    {
        std::string zoneName;
        std::getline(ss, zoneName);
        zoneName = trim(zoneName);
        return createZone(zoneName) ? "OK:Zone created" : "ERROR:Zone already exists";
    }
    else if (cmd == "DELETE_ZONE")
    {
        std::string zoneName;
        std::getline(ss, zoneName);
        zoneName = trim(zoneName);
        return deleteZone(zoneName) ? "OK:Zone deleted" : "ERROR:Zone not found";
    }
    else if (cmd == "ADD_RECORD")
    {
        std::string zoneName, name, type, dnsClass, ttl, value;
        std::getline(ss, zoneName, ':');
        std::getline(ss, name, ':');
        std::getline(ss, type, ':');
        std::getline(ss, dnsClass, ':');
        std::getline(ss, ttl, ':');
        std::getline(ss, value);

        zoneName = trim(zoneName);
        name = trim(name);
        type = trim(type);
        dnsClass = trim(dnsClass);
        ttl = trim(ttl);
        value = trim(value);

        DRSRecord record;
        record.name = name;
        record.type = std::stoi(type);
        record.dnsClass = std::stoi(dnsClass);
        record.ttl = std::stoi(ttl);
        record.value = value;
        record.priority = 0;

        return addRecord(zoneName, record) ? "OK:Record added" : "ERROR:Zone not found";
    }
    else if (cmd == "DELETE_RECORD")
    {
        std::string zoneName, recordName;
        std::getline(ss, zoneName, ':');
        std::getline(ss, recordName);
        zoneName = trim(zoneName);
        recordName = trim(recordName);
        return deleteRecord(zoneName, recordName) ? "OK:Record deleted" : "ERROR:Record not found";
    }
    else if (cmd == "GET_ZONES")
    {
        std::string response = "ZONES:";
        auto zoneList = getZones();
        for (size_t i = 0; i < zoneList.size(); i++)
        {
            response += zoneList[i];
            if (i < zoneList.size() - 1)
                response += ",";
        }
        return response;
    }
    else if (cmd == "GET_RECORDS")
    {
        std::string zoneName;
        std::getline(ss, zoneName);
        zoneName = trim(zoneName);
        auto records = getRecords(zoneName);
        std::string response = "RECORDS:";
        for (size_t i = 0; i < records.size(); i++)
        {
            const auto &record = records[i];
            response += record.name + "|" + std::to_string(record.type) + "|" +
                        std::to_string(record.dnsClass) + "|" + std::to_string(record.ttl) + "|" +
                        record.value;
            if (i < records.size() - 1)
                response += ",";
        }
        return response;
    }
    else if (cmd == "SAVE")
    {
        return saveToFile("drs_data.json") ? "OK:Data saved" : "ERROR:Failed to save";
    }
    else if (cmd == "LOAD")
    {
        return loadFromFile("drs_data.json") ? "OK:Data loaded" : "ERROR:Failed to load";
    }
    else if (cmd == "SET_WEB_PATH")
    {
        std::string zoneName, webPath;
        std::getline(ss, zoneName, ':');
        std::getline(ss, webPath);
        zoneName = trim(zoneName);
        webPath = trim(webPath);
        return setWebPath(zoneName, webPath) ? "OK:Web path set" : "ERROR:Zone not found";
    }
    else if (cmd == "GET_WEB_PATH")
    {
        std::string zoneName;
        std::getline(ss, zoneName);
        zoneName = trim(zoneName);
        std::string webPath = getWebPath(zoneName);
        if (webPath.empty())
        {
            return "ERROR:No web path configured";
        }
        return "WEB_PATH:" + webPath;
    }
    else if (cmd == "GET_LB_STATS")
    {
        if (!loadBalancingEnabled || !loadBalancer)
        {
            return "ERROR:Load balancing not enabled";
        }
        std::string stats;
        loadBalancer->getLoadBalancerStats(stats);
        return stats;  // Retourner les stats directement sans préfixe OK:
    }
    else if (cmd == "SET_LB_STRATEGY")
    {
        std::string strategyStr;
        std::getline(ss, strategyStr);
        strategyStr = trim(strategyStr);
        
        if (!loadBalancingEnabled || !loadBalancer)
        {
            return "ERROR:Load balancing not enabled";
        }

        LoadBalancingStrategy strategy;
        if (strategyStr == "ROUND_ROBIN")
            strategy = LoadBalancingStrategy::ROUND_ROBIN;
        else if (strategyStr == "LEAST_CONNECTIONS")
            strategy = LoadBalancingStrategy::LEAST_CONNECTIONS;
        else if (strategyStr == "WEIGHTED_ROUND_ROBIN")
            strategy = LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN;
        else if (strategyStr == "IP_HASH")
            strategy = LoadBalancingStrategy::IP_HASH;
        else if (strategyStr == "RANDOM")
            strategy = LoadBalancingStrategy::RANDOM;
        else
            return "ERROR:Unknown strategy";

        setLoadBalancingStrategy(strategy);
        return "OK:Strategy changed to " + strategyStr;
    }

    return "ERROR:Unknown command";
}

void DRSServer::handleSocketRequest(int clientSocket)
{
    char buffer[4096];
    ssize_t recvLen = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (recvLen > 0)
    {
        buffer[recvLen] = '\0';
        std::string command(buffer);
        std::string response = processSocketCommand(command);
        response += "\nEND_RESPONSE\n";
        send(clientSocket, response.c_str(), response.length(), 0);
        std::cout << "Socket command: " << command << " -> " << response << std::endl;
    }

    close(clientSocket);
}

bool DRSServer::startSocketAPI()
{
    if (socketAPIRunning)
        return false;

    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket < 0)
    {
        std::cerr << "Socket creation failed for API" << std::endl;
        return false;
    }

    int reuse = 1;
    if (setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse)) < 0)
    {
        std::cerr << "setsockopt failed" << std::endl;
        close(listenSocket);
        return false;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    serverAddr.sin_port = htons(5354);

    if (bind(listenSocket, (sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        std::cerr << "Bind failed for Socket API on port 5354" << std::endl;
        close(listenSocket);
        return false;
    }

    if (listen(listenSocket, 5) < 0)
    {
        std::cerr << "Listen failed" << std::endl;
        close(listenSocket);
        return false;
    }

    socketAPIRunning = true;
    std::cout << "Socket API started on port 5354 (TCP)" << std::endl;

    std::thread([this, listenSocket]()
                {
        while (socketAPIRunning) {
            sockaddr_in clientAddr;
            socklen_t clientAddrLen = sizeof(clientAddr);
            
            int clientSocket = accept(listenSocket, (sockaddr*)&clientAddr, &clientAddrLen);
            if (clientSocket < 0) {
                if (socketAPIRunning) {
                    std::cerr << "Accept failed" << std::endl;
                }
                continue;
            }
            
            std::thread(&DRSServer::handleSocketRequest, this, clientSocket).detach();
        }
        close(listenSocket); })
        .detach();

    return true;
}

void DRSServer::stopSocketAPI()
{
    socketAPIRunning = false;
    std::cout << "Socket API stopped" << std::endl;
}

bool DRSServer::isSocketAPIRunning() const
{
    return socketAPIRunning;
}
