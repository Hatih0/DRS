#include "DRSServer.h"
#include <iostream>
#include <cstring>
#include <algorithm>

DRSServer::DRSServer(int port)
    : port(port), running(false), drsProxyRunning(false), socketAPIRunning(false), 
      loadBalancer(nullptr), loadBalancingEnabled(false)
{
    // Initialisation pour Linux (pas besoin de WSAStartup)
}

DRSServer::~DRSServer()
{
    if (running)
        stop();
    if (loadBalancer)
    {
        loadBalancer->stopHealthChecks();
        delete loadBalancer;
        loadBalancer = nullptr;
    }
}

bool DRSServer::start()
{
    if (running)
        return false;
    running = true;
    std::cout << "DRS Server started on port " << port << std::endl;
    return true;
}

void DRSServer::stop()
{
    running = false;
    std::cout << "DRS Server stopped" << std::endl;
}

bool DRSServer::isRunning() const
{
    return running;
}

std::string DRSServer::processQuery(const std::string &queryData)
{
    // Traitement basique des requêtes
    return "";
}

void DRSServer::handleRequest(const std::string &request)
{
    // À implémenter
}

std::string DRSServer::buildResponse(const std::string &query)
{
    return "";
}

std::string DRSServer::buildDRSResponse(const std::string &domainName, uint16_t recordType)
{
    std::vector<DRSRecord> records = resolveRecord(domainName, recordType);
    if (records.empty())
    {
        return "";
    }
    std::string response;
    for (const auto &record : records)
    {
        response += record.value + "|";
    }
    return response;
}

// ============ Méthodes de Load Balancing ============

bool DRSServer::enableLoadBalancing(LoadBalancingStrategy strategy)
{
    if (loadBalancer != nullptr)
    {
        std::cerr << "Load balancer already enabled" << std::endl;
        return false;
    }

    loadBalancer = new DRSLoadBalancer(strategy);
    loadBalancingEnabled = true;
    std::cout << "Load balancing enabled" << std::endl;
    return true;
}

void DRSServer::disableLoadBalancing()
{
    if (loadBalancer)
    {
        loadBalancer->stopHealthChecks();
        delete loadBalancer;
        loadBalancer = nullptr;
        loadBalancingEnabled = false;
        std::cout << "Load balancing disabled" << std::endl;
    }
}

bool DRSServer::isLoadBalancingEnabled() const
{
    return loadBalancingEnabled && loadBalancer != nullptr;
}

bool DRSServer::addBackendServer(const std::string &host, uint16_t port, uint16_t weight)
{
    if (!loadBalancer)
    {
        std::cerr << "Load balancer not initialized" << std::endl;
        return false;
    }
    return loadBalancer->addBackendServer(host, port, weight);
}

bool DRSServer::removeBackendServer(const std::string &host, uint16_t port)
{
    if (!loadBalancer)
    {
        std::cerr << "Load balancer not initialized" << std::endl;
        return false;
    }
    return loadBalancer->removeBackendServer(host, port);
}

void DRSServer::setLoadBalancingStrategy(LoadBalancingStrategy strategy)
{
    if (loadBalancer)
    {
        loadBalancer->setStrategy(strategy);
    }
}

void DRSServer::startHealthChecks()
{
    if (loadBalancer)
    {
        loadBalancer->startHealthChecks();
    }
}

void DRSServer::stopHealthChecks()
{
    if (loadBalancer)
    {
        loadBalancer->stopHealthChecks();
    }
}

std::string DRSServer::getLoadBalancerStats()
{
    std::string stats;
    if (loadBalancer)
    {
        loadBalancer->getLoadBalancerStats(stats);
    }
    else
    {
        stats = "Load balancer not initialized";
    }
    return stats;
}

const std::vector<BackendServer> &DRSServer::getBackendServers() const
{
    static const std::vector<BackendServer> empty;
    if (loadBalancer)
    {
        return loadBalancer->getBackendServers();
    }
    return empty;
}