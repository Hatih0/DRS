#ifndef DRS_LOAD_BALANCER_H
#define DRS_LOAD_BALANCER_H

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <chrono>
#include <pthread.h>

// Énumération des stratégies de load balancing
enum class LoadBalancingStrategy
{
    ROUND_ROBIN,        // Distribution circulaire
    LEAST_CONNECTIONS,  // Vers le serveur avec le moins de connexions
    WEIGHTED_ROUND_ROBIN, // Round-robin pondéré
    IP_HASH,           // Hash basé sur l'IP du client
    RANDOM             // Sélection aléatoire
};

// Structure pour représenter un serveur backend
struct BackendServer
{
    std::string host;
    uint16_t port;
    uint16_t weight;           // Poids pour weighted round-robin (1-100)
    bool isHealthy;            // État de santé du serveur
    int activeConnections;     // Nombre de connexions actives
    std::chrono::system_clock::time_point lastHealthCheck;
    uint32_t totalRequests;    // Nombre total de requêtes traitées
    uint32_t failedRequests;   // Nombre de requêtes échouées
};

// Classe principale du load balancer
class DRSLoadBalancer
{
private:
    LoadBalancingStrategy strategy;
    std::vector<BackendServer> backendServers;
    size_t currentIndex;           // Index pour round-robin
    pthread_mutex_t serversMutex;
    pthread_t healthCheckThread;
    bool healthCheckRunning;
    uint32_t healthCheckInterval;  // En secondes

    // Méthodes privées
    void runHealthChecks();
    bool checkServerHealth(const std::string &host, uint16_t port);
    static void *healthCheckThreadWrapper(void *arg);
    std::string hashClientIP(const std::string &clientIP);
    int selectServerByRoundRobin();
    int selectServerByLeastConnections();
    int selectServerByWeightedRoundRobin();
    int selectServerByIpHash(const std::string &clientIP);
    int selectServerByRandom();

public:
    DRSLoadBalancer(LoadBalancingStrategy strategy = LoadBalancingStrategy::ROUND_ROBIN);
    ~DRSLoadBalancer();

    // Gestion des serveurs backend
    bool addBackendServer(const std::string &host, uint16_t port, uint16_t weight = 1);
    bool removeBackendServer(const std::string &host, uint16_t port);
    const std::vector<BackendServer> &getBackendServers() const;
    int getHealthyServerCount() const;

    // Sélection du serveur
    BackendServer *selectServer(const std::string &clientIP = "");
    BackendServer *getServer(int index);

    // Configuration
    void setStrategy(LoadBalancingStrategy newStrategy);
    LoadBalancingStrategy getStrategy() const;
    void setHealthCheckInterval(uint32_t intervalSeconds);

    // Gestion de la santé
    bool startHealthChecks();
    void stopHealthChecks();
    bool isHealthCheckRunning() const;
    void markServerHealthy(const std::string &host, uint16_t port, bool healthy);
    void updateServerStats(const std::string &host, uint16_t port, bool success);

    // Statistiques
    void getLoadBalancerStats(std::string &output);
    int getTotalActiveConnections() const;
};

#endif // DRS_LOAD_BALANCER_H
