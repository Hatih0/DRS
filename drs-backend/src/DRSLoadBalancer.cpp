#include "DRSLoadBalancer.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <climits>

DRSLoadBalancer::DRSLoadBalancer(LoadBalancingStrategy strategy)
    : strategy(strategy), currentIndex(0), healthCheckRunning(false), healthCheckInterval(30)
{
    pthread_mutex_init(&serversMutex, nullptr);
    srand(time(nullptr)); // Initialiser le générateur aléatoire
}

DRSLoadBalancer::~DRSLoadBalancer()
{
    stopHealthChecks();
    pthread_mutex_destroy(&serversMutex);
}

bool DRSLoadBalancer::addBackendServer(const std::string &host, uint16_t port, uint16_t weight)
{
    if (weight < 1 || weight > 100)
    {
        std::cerr << "Weight must be between 1 and 100" << std::endl;
        return false;
    }

    pthread_mutex_lock(&serversMutex);

    // Vérifier si le serveur existe déjà
    for (const auto &server : backendServers)
    {
        if (server.host == host && server.port == port)
        {
            pthread_mutex_unlock(&serversMutex);
            std::cerr << "Server already exists: " << host << ":" << port << std::endl;
            return false;
        }
    }

    BackendServer newServer;
    newServer.host = host;
    newServer.port = port;
    newServer.weight = weight;
    newServer.isHealthy = true;
    newServer.activeConnections = 0;
    newServer.lastHealthCheck = std::chrono::system_clock::now();
    newServer.totalRequests = 0;
    newServer.failedRequests = 0;

    backendServers.push_back(newServer);
    pthread_mutex_unlock(&serversMutex);

    std::cout << "Backend server added: " << host << ":" << port << " (weight: " << weight << ")" << std::endl;
    return true;
}

bool DRSLoadBalancer::removeBackendServer(const std::string &host, uint16_t port)
{
    pthread_mutex_lock(&serversMutex);

    auto it = std::find_if(backendServers.begin(), backendServers.end(),
                          [&](const BackendServer &s) { return s.host == host && s.port == port; });

    if (it == backendServers.end())
    {
        pthread_mutex_unlock(&serversMutex);
        return false;
    }

    backendServers.erase(it);
    pthread_mutex_unlock(&serversMutex);

    std::cout << "Backend server removed: " << host << ":" << port << std::endl;
    return true;
}

const std::vector<BackendServer> &DRSLoadBalancer::getBackendServers() const
{
    return backendServers;
}

int DRSLoadBalancer::getHealthyServerCount() const
{
    int count = 0;
    for (const auto &server : backendServers)
    {
        if (server.isHealthy)
            count++;
    }
    return count;
}

BackendServer *DRSLoadBalancer::selectServer(const std::string &clientIP)
{
    pthread_mutex_lock(&serversMutex);

    if (backendServers.empty())
    {
        pthread_mutex_unlock(&serversMutex);
        return nullptr;
    }

    int selectedIndex = -1;

    switch (strategy)
    {
    case LoadBalancingStrategy::ROUND_ROBIN:
        selectedIndex = selectServerByRoundRobin();
        break;
    case LoadBalancingStrategy::LEAST_CONNECTIONS:
        selectedIndex = selectServerByLeastConnections();
        break;
    case LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN:
        selectedIndex = selectServerByWeightedRoundRobin();
        break;
    case LoadBalancingStrategy::IP_HASH:
        selectedIndex = selectServerByIpHash(clientIP);
        break;
    case LoadBalancingStrategy::RANDOM:
        selectedIndex = selectServerByRandom();
        break;
    default:
        selectedIndex = selectServerByRoundRobin();
    }

    if (selectedIndex >= 0 && selectedIndex < (int)backendServers.size())
    {
        backendServers[selectedIndex].activeConnections++;
        pthread_mutex_unlock(&serversMutex);
        return &backendServers[selectedIndex];
    }

    pthread_mutex_unlock(&serversMutex);
    return nullptr;
}

BackendServer *DRSLoadBalancer::getServer(int index)
{
    pthread_mutex_lock(&serversMutex);
    if (index < 0 || index >= (int)backendServers.size())
    {
        pthread_mutex_unlock(&serversMutex);
        return nullptr;
    }
    BackendServer *server = &backendServers[index];
    pthread_mutex_unlock(&serversMutex);
    return server;
}

void DRSLoadBalancer::setStrategy(LoadBalancingStrategy newStrategy)
{
    strategy = newStrategy;
    std::cout << "Load balancing strategy changed" << std::endl;
}

LoadBalancingStrategy DRSLoadBalancer::getStrategy() const
{
    return strategy;
}

void DRSLoadBalancer::setHealthCheckInterval(uint32_t intervalSeconds)
{
    if (intervalSeconds < 5)
        healthCheckInterval = 5;
    else if (intervalSeconds > 300)
        healthCheckInterval = 300;
    else
        healthCheckInterval = intervalSeconds;
}

int DRSLoadBalancer::selectServerByRoundRobin()
{
    int healthyCount = 0;
    for (const auto &server : backendServers)
    {
        if (server.isHealthy)
            healthyCount++;
    }

    if (healthyCount == 0)
        return -1;

    int attempts = 0;
    while (attempts < (int)backendServers.size())
    {
        int index = currentIndex % backendServers.size();
        currentIndex++;
        if (backendServers[index].isHealthy)
            return index;
        attempts++;
    }
    return -1;
}

int DRSLoadBalancer::selectServerByLeastConnections()
{
    int minConnections = INT_MAX;
    int selectedIndex = -1;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy && backendServers[i].activeConnections < minConnections)
        {
            minConnections = backendServers[i].activeConnections;
            selectedIndex = i;
        }
    }

    return selectedIndex;
}

int DRSLoadBalancer::selectServerByWeightedRoundRobin()
{
    int totalWeight = 0;
    for (const auto &server : backendServers)
    {
        if (server.isHealthy)
            totalWeight += server.weight;
    }

    if (totalWeight == 0)
        return -1;

    int randomChoice = rand() % totalWeight;
    int currentWeight = 0;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy)
        {
            currentWeight += backendServers[i].weight;
            if (randomChoice < currentWeight)
                return i;
        }
    }

    return -1;
}

int DRSLoadBalancer::selectServerByIpHash(const std::string &clientIP)
{
    if (clientIP.empty())
        return selectServerByRoundRobin();

    // Calculer un hash simple de l'IP
    unsigned long hash = 0;
    for (char c : clientIP)
    {
        hash = ((hash << 5) + hash) + c;
    }

    int healthyCount = 0;
    int selectedIndex = -1;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy)
            healthyCount++;
    }

    if (healthyCount == 0)
        return -1;

    selectedIndex = hash % healthyCount;
    int count = 0;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy)
        {
            if (count == selectedIndex)
                return i;
            count++;
        }
    }

    return -1;
}

int DRSLoadBalancer::selectServerByRandom()
{
    int healthyCount = 0;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy)
            healthyCount++;
    }

    if (healthyCount == 0)
        return -1;

    int randomChoice = rand() % healthyCount;
    int count = 0;

    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        if (backendServers[i].isHealthy)
        {
            if (count == randomChoice)
                return i;
            count++;
        }
    }

    return -1;
}

bool DRSLoadBalancer::startHealthChecks()
{
    if (healthCheckRunning)
        return false;

    healthCheckRunning = true;
    if (pthread_create(&healthCheckThread, nullptr, healthCheckThreadWrapper, this) != 0)
    {
        healthCheckRunning = false;
        std::cerr << "Failed to start health check thread" << std::endl;
        return false;
    }

    std::cout << "Health checks started" << std::endl;
    return true;
}

void DRSLoadBalancer::stopHealthChecks()
{
    if (!healthCheckRunning)
        return;

    healthCheckRunning = false;
    pthread_join(healthCheckThread, nullptr);
    std::cout << "Health checks stopped" << std::endl;
}

bool DRSLoadBalancer::isHealthCheckRunning() const
{
    return healthCheckRunning;
}

void *DRSLoadBalancer::healthCheckThreadWrapper(void *arg)
{
    DRSLoadBalancer *balancer = (DRSLoadBalancer *)arg;
    balancer->runHealthChecks();
    return nullptr;
}

void DRSLoadBalancer::runHealthChecks()
{
    // Détecter l'IP locale
    std::string localIP = "192.168.193.166";
    
    while (healthCheckRunning)
    {
        sleep(healthCheckInterval);

        pthread_mutex_lock(&serversMutex);
        for (auto &server : backendServers)
        {
            // Le serveur local est toujours HEALTHY (c'est nous!)
            if (server.host == localIP || server.host == "127.0.0.1")
            {
                if (!server.isHealthy)
                {
                    server.isHealthy = true;
                    std::cout << "Server " << server.host << ":" << server.port << " is LOCAL, always HEALTHY" << std::endl;
                }
                server.lastHealthCheck = std::chrono::system_clock::now();
                continue;
            }

            bool isHealthy = checkServerHealth(server.host, server.port);
            if (isHealthy != server.isHealthy)
            {
                server.isHealthy = isHealthy;
                if (isHealthy)
                {
                    std::cout << "Server " << server.host << ":" << server.port << " is now HEALTHY" << std::endl;
                }
                else
                {
                    std::cout << "Server " << server.host << ":" << server.port << " is now UNHEALTHY" << std::endl;
                }
            }
            server.lastHealthCheck = std::chrono::system_clock::now();
        }
        pthread_mutex_unlock(&serversMutex);
    }
}

bool DRSLoadBalancer::checkServerHealth(const std::string &host, uint16_t port)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1)
        return false;

    // Timeout de 2 secondes
    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &addr.sin_addr);

    int result = connect(sock, (struct sockaddr *)&addr, sizeof(addr));
    close(sock);

    return result == 0;
}

void DRSLoadBalancer::markServerHealthy(const std::string &host, uint16_t port, bool healthy)
{
    pthread_mutex_lock(&serversMutex);

    for (auto &server : backendServers)
    {
        if (server.host == host && server.port == port)
        {
            server.isHealthy = healthy;
            break;
        }
    }

    pthread_mutex_unlock(&serversMutex);
}

void DRSLoadBalancer::updateServerStats(const std::string &host, uint16_t port, bool success)
{
    pthread_mutex_lock(&serversMutex);

    for (auto &server : backendServers)
    {
        if (server.host == host && server.port == port)
        {
            server.totalRequests++;
            if (!success)
                server.failedRequests++;
            if (server.activeConnections > 0)
                server.activeConnections--;
            break;
        }
    }

    pthread_mutex_unlock(&serversMutex);
}

void DRSLoadBalancer::getLoadBalancerStats(std::string &output)
{
    pthread_mutex_lock(&serversMutex);

    std::stringstream ss;
    ss << "=== Load Balancer Statistics ===\n";
    ss << "Strategy: ";

    switch (strategy)
    {
    case LoadBalancingStrategy::ROUND_ROBIN:
        ss << "Round Robin\n";
        break;
    case LoadBalancingStrategy::LEAST_CONNECTIONS:
        ss << "Least Connections\n";
        break;
    case LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN:
        ss << "Weighted Round Robin\n";
        break;
    case LoadBalancingStrategy::IP_HASH:
        ss << "IP Hash\n";
        break;
    case LoadBalancingStrategy::RANDOM:
        ss << "Random\n";
        break;
    default:
        ss << "Unknown\n";
    }

    ss << "Total Backend Servers: " << backendServers.size() << "\n";
    ss << "Healthy Servers: " << getHealthyServerCount() << "\n";
    ss << "Health Check Running: " << (healthCheckRunning ? "Yes" : "No") << "\n\n";

    // Format pour le tableau (parseable)
    ss << "SERVERS:\n";
    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        const auto &server = backendServers[i];
        
        // Calcul du taux de succès
        double successRate = 0.0;
        if (server.totalRequests > 0)
        {
            successRate = ((server.totalRequests - server.failedRequests) * 100.0) / server.totalRequests;
        }

        // Format : host|port|status|activeConnections|totalRequests|failedRequests|successRate
        ss << server.host << "|"
           << server.port << "|"
           << (server.isHealthy ? "HEALTHY" : "UNHEALTHY") << "|"
           << server.activeConnections << "|"
           << server.totalRequests << "|"
           << server.failedRequests << "|"
           << successRate << "%\n";
    }

    // Format lisible
    ss << "\nDETAILS:\n";
    for (size_t i = 0; i < backendServers.size(); ++i)
    {
        const auto &server = backendServers[i];
        ss << "Server " << (i + 1) << ": " << server.host << ":" << server.port << "\n";
        ss << "  Status: " << (server.isHealthy ? "HEALTHY" : "UNHEALTHY") << "\n";
        ss << "  Weight: " << server.weight << "\n";
        ss << "  Active Connections: " << server.activeConnections << "\n";
        ss << "  Total Requests: " << server.totalRequests << "\n";
        ss << "  Failed Requests: " << server.failedRequests << "\n";

        if (server.totalRequests > 0)
        {
            double successRate = ((server.totalRequests - server.failedRequests) * 100.0) / server.totalRequests;
            ss << "  Success Rate: " << successRate << "%\n";
        }

        ss << "\n";
    }

    output = ss.str();
    pthread_mutex_unlock(&serversMutex);
}

int DRSLoadBalancer::getTotalActiveConnections() const
{
    int total = 0;
    for (const auto &server : backendServers)
    {
        total += server.activeConnections;
    }
    return total;
}
