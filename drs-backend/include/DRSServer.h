#ifndef DRS_SERVER_H
#define DRS_SERVER_H

#include <string>
#include <map>
#include <vector>
#include <cstdint>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <unistd.h>
#include "DRSLoadBalancer.h"

// Structure pour un enregistrement DRS
struct DRSRecord
{
    std::string name;
    uint16_t type;     // A, AAAA, CNAME, MX, TXT, NS, SOA
    uint16_t dnsClass; // IN, CH, HS, ANY
    uint32_t ttl;
    std::string value;
    uint16_t priority; // Pour MX
};

// Structure pour une zone
struct DRSZone
{
    std::string zoneName;
    std::vector<DRSRecord> records;
    bool isActive;
};

// Classe principale du serveur DRS
class DRSServer
{
public:
    DRSServer(int port = 5353);
    ~DRSServer();

    // Gestion du serveur
    bool start();
    void stop();
    bool isRunning() const;

    // Serveur DRS proxy (port 5353)
    bool startDRSProxy();
    void stopDRSProxy();
    bool isDRSProxyRunning() const;

    // API Socket TCP (port 5354) pour le frontend
    bool startSocketAPI();
    void stopSocketAPI();
    bool isSocketAPIRunning() const;

    // Gestion des zones
    bool createZone(const std::string &zoneName);
    bool deleteZone(const std::string &zoneName);
    std::vector<std::string> getZones() const;

    // Gestion des enregistrements
    bool addRecord(const std::string &zoneName, const DRSRecord &record);
    bool deleteRecord(const std::string &zoneName, const std::string &recordName);
    std::vector<DRSRecord> getRecords(const std::string &zoneName) const;
    std::vector<DRSRecord> resolveRecord(const std::string &name, uint16_t type) const;

    // Gestion des chemins web par zone
    bool setWebPath(const std::string &zoneName, const std::string &webPath);
    std::string getWebPath(const std::string &zoneName) const;

    // Requêtes
    std::string processQuery(const std::string &queryData);

    // Persistance
    bool saveToFile(const std::string &filename);
    bool loadFromFile(const std::string &filename);

    // Load Balancing
    bool enableLoadBalancing(LoadBalancingStrategy strategy = LoadBalancingStrategy::ROUND_ROBIN);
    void disableLoadBalancing();
    bool isLoadBalancingEnabled() const;
    bool addBackendServer(const std::string &host, uint16_t port, uint16_t weight = 1);
    bool removeBackendServer(const std::string &host, uint16_t port);
    void setLoadBalancingStrategy(LoadBalancingStrategy strategy);
    void startHealthChecks();
    void stopHealthChecks();
    DRSLoadBalancer *loadBalancer;
    bool loadBalancingEnabled;
    std::string getLoadBalancerStats();
    const std::vector<BackendServer> &getBackendServers() const;

private:
    int port;
    bool running;
    bool drsProxyRunning;
    bool socketAPIRunning;
    std::map<std::string, DRSZone> zones;
    std::map<std::string, std::string> zoneWebPaths; // Zone → Web Root Path
    std::string lastDNSResponse; // Dernière réponse DNS à envoyer
    pthread_t drsProxyThread;
    pthread_t socketAPIThread;

    void handleRequest(const std::string &request);
    std::string buildResponse(const std::string &query);
    void handleDRSRequest(const std::string &request, const std::string &clientAddr, int clientPort);
    void listenOnSocket(int sock, const std::string &label);
    std::string buildDRSResponse(const std::string &domainName, uint16_t recordType);
    std::string encodeDRSResponse(const std::vector<DRSRecord> &records, uint16_t requestId);
    std::string decodeDRSQuery(const std::string &data, uint16_t &outRequestId, std::string &outDomainName, uint16_t &outRecordType);
    void handleSocketRequest(int clientSocket);
    std::string processSocketCommand(const std::string &command);
};

#endif // DRS_SERVER_H
