#include "../include/DRSLoadBalancer.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>

// Fonction pour simuler des requêtes
void simulateRequests(DRSLoadBalancer &lb, int numRequests)
{
    std::vector<std::string> clientIPs = {
        "192.168.1.100",
        "192.168.1.101",
        "192.168.1.102",
        "192.168.1.103"
    };

    std::cout << "\nSimulating " << numRequests << " requests..." << std::endl;

    for (int i = 0; i < numRequests; ++i)
    {
        // Sélectionner un client aléatoire
        std::string clientIP = clientIPs[i % clientIPs.size()];

        // Sélectionner un serveur via le load balancer
        BackendServer *server = lb.selectServer(clientIP);

        if (server)
        {
            std::cout << "Request #" << (i + 1) << " from " << clientIP 
                      << " -> " << server->host << ":" << server->port << std::endl;

            // Simuler le traitement
            std::this_thread::sleep_for(std::chrono::milliseconds(100));

            // Simuler une chance de succès de 95%
            bool success = (rand() % 100) < 95;
            lb.updateServerStats(server->host, server->port, success);
        }
        else
        {
            std::cout << "Request #" << (i + 1) << " - NO HEALTHY SERVER AVAILABLE" << std::endl;
        }
    }
}

// Test 1: Round Robin
void testRoundRobin()
{
    std::cout << "\n========== TEST 1: ROUND ROBIN ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::ROUND_ROBIN);

    std::cout << "\nAdding servers..." << std::endl;
    lb.addBackendServer("192.168.1.10", 8080);
    lb.addBackendServer("192.168.1.11", 8080);
    lb.addBackendServer("192.168.1.12", 8080);

    lb.startHealthChecks();
    std::this_thread::sleep_for(std::chrono::seconds(2));

    simulateRequests(lb, 10);

    std::string stats;
    lb.getLoadBalancerStats(stats);
    std::cout << "\n" << stats << std::endl;

    lb.stopHealthChecks();
}

// Test 2: Least Connections
void testLeastConnections()
{
    std::cout << "\n========== TEST 2: LEAST CONNECTIONS ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::LEAST_CONNECTIONS);

    std::cout << "\nAdding servers..." << std::endl;
    lb.addBackendServer("192.168.1.20", 8080);
    lb.addBackendServer("192.168.1.21", 8080);
    lb.addBackendServer("192.168.1.22", 8080);

    simulateRequests(lb, 10);

    std::string stats;
    lb.getLoadBalancerStats(stats);
    std::cout << "\n" << stats << std::endl;
}

// Test 3: Weighted Round Robin
void testWeightedRoundRobin()
{
    std::cout << "\n========== TEST 3: WEIGHTED ROUND ROBIN ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN);

    std::cout << "\nAdding servers with weights..." << std::endl;
    lb.addBackendServer("192.168.1.30", 8080, 1);  // 25%
    lb.addBackendServer("192.168.1.31", 8080, 2);  // 50%
    lb.addBackendServer("192.168.1.32", 8080, 1);  // 25%

    simulateRequests(lb, 20);

    std::string stats;
    lb.getLoadBalancerStats(stats);
    std::cout << "\n" << stats << std::endl;
}

// Test 4: IP Hash
void testIpHash()
{
    std::cout << "\n========== TEST 4: IP HASH ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::IP_HASH);

    std::cout << "\nAdding servers..." << std::endl;
    lb.addBackendServer("192.168.1.40", 8080);
    lb.addBackendServer("192.168.1.41", 8080);
    lb.addBackendServer("192.168.1.42", 8080);

    std::cout << "\nTesting IP persistence (same IP -> same server)..." << std::endl;
    std::string testIP = "10.0.0.100";

    std::cout << "\nSending 5 requests from " << testIP << ":" << std::endl;
    for (int i = 0; i < 5; ++i)
    {
        BackendServer *server = lb.selectServer(testIP);
        if (server)
        {
            std::cout << "  Request #" << (i + 1) << " -> " << server->host << std::endl;
            lb.updateServerStats(server->host, server->port, true);
        }
    }

    std::string stats;
    lb.getLoadBalancerStats(stats);
    std::cout << "\n" << stats << std::endl;
}

// Test 5: Dynamic Server Management
void testDynamicManagement()
{
    std::cout << "\n========== TEST 5: DYNAMIC SERVER MANAGEMENT ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::ROUND_ROBIN);

    std::cout << "\nAdding initial servers..." << std::endl;
    lb.addBackendServer("192.168.1.50", 8080);
    lb.addBackendServer("192.168.1.51", 8080);

    std::cout << "Initial server count: " << lb.getBackendServers().size() << std::endl;

    std::cout << "\nSimulating requests..." << std::endl;
    for (int i = 0; i < 5; ++i)
    {
        BackendServer *server = lb.selectServer();
        if (server)
        {
            std::cout << "Request #" << (i + 1) << " -> " << server->host << std::endl;
            lb.updateServerStats(server->host, server->port, true);
        }
    }

    std::cout << "\nAdding new server..." << std::endl;
    lb.addBackendServer("192.168.1.52", 8080);
    std::cout << "New server count: " << lb.getBackendServers().size() << std::endl;

    std::cout << "\nContinuing requests..." << std::endl;
    for (int i = 0; i < 5; ++i)
    {
        BackendServer *server = lb.selectServer();
        if (server)
        {
            std::cout << "Request #" << (i + 6) << " -> " << server->host << std::endl;
            lb.updateServerStats(server->host, server->port, true);
        }
    }

    std::cout << "\nRemoving a server..." << std::endl;
    lb.removeBackendServer("192.168.1.50", 8080);
    std::cout << "Server count after removal: " << lb.getBackendServers().size() << std::endl;

    std::string stats;
    lb.getLoadBalancerStats(stats);
    std::cout << "\n" << stats << std::endl;
}

// Test 6: Health Check Simulation
void testHealthChecks()
{
    std::cout << "\n========== TEST 6: HEALTH CHECKS ==========" << std::endl;

    DRSLoadBalancer lb(LoadBalancingStrategy::ROUND_ROBIN);
    lb.setHealthCheckInterval(5);  // Check every 5 seconds

    std::cout << "\nAdding servers..." << std::endl;
    lb.addBackendServer("192.168.1.60", 8080);
    lb.addBackendServer("192.168.1.61", 8080);
    lb.addBackendServer("192.168.1.62", 8080);

    std::cout << "\nStarting health checks..." << std::endl;
    lb.startHealthChecks();

    std::string stats1;
    lb.getLoadBalancerStats(stats1);
    std::cout << "Checking server 1 health...\n" << stats1 << std::endl;

    std::cout << "Marking server 1 as unhealthy..." << std::endl;
    lb.markServerHealthy("192.168.1.60", 8080, false);

    std::string stats2;
    lb.getLoadBalancerStats(stats2);
    std::cout << "\n" << stats2 << std::endl;

    std::cout << "Marking server 1 as healthy..." << std::endl;
    lb.markServerHealthy("192.168.1.60", 8080, true);

    std::string stats3;
    lb.getLoadBalancerStats(stats3);
    std::cout << "\n" << stats3 << std::endl;

    lb.stopHealthChecks();
}

int main()
{
    std::cout << "╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║     DRS Load Balancer - Comprehensive Test Suite           ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;

    srand(time(nullptr));

    // Run all tests
    testRoundRobin();
    std::this_thread::sleep_for(std::chrono::seconds(1));

    testLeastConnections();
    std::this_thread::sleep_for(std::chrono::seconds(1));

    testWeightedRoundRobin();
    std::this_thread::sleep_for(std::chrono::seconds(1));

    testIpHash();
    std::this_thread::sleep_for(std::chrono::seconds(1));

    testDynamicManagement();
    std::this_thread::sleep_for(std::chrono::seconds(1));

    testHealthChecks();

    std::cout << "\n╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║                  All Tests Completed!                      ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;

    return 0;
}
