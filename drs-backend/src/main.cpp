#include "DRSServer.h"
#include "DRSWebServer.h"
#include <iostream>
#include <thread>
#include <string>

// Demo de Load Balancing
void demonstrateLoadBalancing()
{
    std::cout << "\n========== Load Balancing Demo ==========" << std::endl;
    
    DRSServer server(5353);

    if (!server.start())
    {
        std::cerr << "Failed to start DRS Server" << std::endl;
        return;
    }

    // Charger les données persistantes
    std::cout << "Loading persistent data..." << std::endl;
    if (!server.loadFromFile("drs_data.json"))
    {
        std::cout << "No existing data found, creating default zone..." << std::endl;
        server.createZone("example.local");

        DRSRecord rec1;
        rec1.name = "www";
        rec1.type = 1;
        rec1.dnsClass = 1;
        rec1.ttl = 3600;
        rec1.value = "127.0.0.1";
        rec1.priority = 0;
        server.addRecord("example.local", rec1);

        server.saveToFile("drs_data.json");
    }

    // ========== Initialiser le Load Balancer ==========
    std::cout << "\n--- Initializing Load Balancer ---" << std::endl;
    
    // Activer le load balancing avec la stratégie Round Robin
    if (server.enableLoadBalancing(LoadBalancingStrategy::ROUND_ROBIN))
    {
        std::cout << "Load Balancer enabled with ROUND_ROBIN strategy" << std::endl;
    }

    // Ajouter des serveurs backend
    std::cout << "\nAdding backend servers:" << std::endl;
    // Remplacez ces IPs par vos vrais serveurs !
    server.addBackendServer("192.168.193.166", 8888, 1);   // Serveur 1 (local), poids 1
    server.addBackendServer("192.168.193.26", 8888, 2);   // Serveur 2 (distant), poids 2 (prioritaire)

    // Démarrer les vérifications de santé
    std::cout << "\nStarting health checks..." << std::endl;
    server.startHealthChecks();

    // Laisser quelques secondes pour que les health checks s'exécutent
    std::cout << "Waiting for initial health checks..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));

    // Afficher les statistiques
    std::cout << "\n--- Load Balancer Statistics ---" << std::endl;
    std::cout << server.getLoadBalancerStats() << std::endl;

    // Démarrer le proxy DRS
    std::cout << "Starting DRS Proxy on port 5353..." << std::endl;
    server.startDRSProxy();

    // Démarrer l'API Socket TCP
    std::cout << "Starting Socket API on port 5354..." << std::endl;
    server.startSocketAPI();

    // Démarrer le serveur web
    std::cout << "Starting Web Server on port 8888..." << std::endl;
    DRSWebServer webServer(8888, &server);
    std::thread webServerThread([&webServer]()
                                { webServer.run(); });
    webServerThread.detach();

    std::cout << "\n========== DRS Server with Load Balancer ==========" << std::endl;
    std::cout << "Status: RUNNING" << std::endl;
    std::cout << "DRS Server: Port 5353" << std::endl;
    std::cout << "Socket API: Port 5354 (for frontend)" << std::endl;
    std::cout << "Web Server: Port 8888 (HTTP)" << std::endl;
    std::cout << "Load Balancer: ENABLED (Round Robin)" << std::endl;
    std::cout << "Backend Servers: 3" << std::endl;
    std::cout << "===================================================\n"
              << std::endl;

    std::cout << "Press Ctrl+C to stop..." << std::endl;

    // Garder le serveur actif
    int counter = 0;
    while (server.isRunning())
    {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
        // Afficher les statistiques toutes les 10 secondes
        counter++;
        if (counter % 3 == 0)  // Tous les 30 secondes
        {
            std::cout << "\n--- Updated Statistics (every 30s) ---" << std::endl;
            std::cout << server.getLoadBalancerStats() << std::endl;
        }
    }

    server.stop();
    server.stopDRSProxy();
    server.stopSocketAPI();
    server.stopHealthChecks();
}

int main(int argc, char *argv[])
{
    // Vérifier les arguments pour activer la démo de load balancing
    bool enableLoadBalancingDemo = false;
    
    if (argc > 1)
    {
        std::string arg = argv[1];
        if (arg == "--with-lb" || arg == "-lb" || arg == "-with-lb")
        {
            enableLoadBalancingDemo = true;
        }
    }

    if (enableLoadBalancingDemo)
    {
        demonstrateLoadBalancing();
    }
    else
    {
        // Mode serveur standard
        DRSServer server(5353);

        if (!server.start())
        {
            std::cerr << "Failed to start DRS Server" << std::endl;
            return 1;
        }

        // Charger les données persistantes
        std::cout << "Loading persistent data..." << std::endl;
        if (!server.loadFromFile("drs_data.json"))
        {
            std::cout << "No existing data found, creating default zone..." << std::endl;
            server.createZone("example.local");

            DRSRecord rec1;
            rec1.name = "www";
            rec1.type = 1;
            rec1.dnsClass = 1;
            rec1.ttl = 3600;
            rec1.value = "127.0.0.1";
            rec1.priority = 0;
            server.addRecord("example.local", rec1);

            DRSRecord rec2;
            rec2.name = "api";
            rec2.type = 1;
            rec2.dnsClass = 1;
            rec2.ttl = 3600;
            rec2.value = "192.168.1.100";
            rec2.priority = 0;
            server.addRecord("example.local", rec2);

            server.saveToFile("drs_data.json");
        }
        else
        {
            std::cout << "Data loaded successfully" << std::endl;
        }

        std::cout << "\nStarting DRS Proxy on port 5353..." << std::endl;
        bool drsStarted = server.startDRSProxy();
        if (!drsStarted)
        {
            std::cout << "Could not start DRS Proxy" << std::endl;
        }

        std::cout << "\nStarting Socket API on port 5354..." << std::endl;
        bool socketStarted = server.startSocketAPI();
        if (!socketStarted)
        {
            std::cout << "Failed to start Socket API" << std::endl;
            return 1;
        }

        std::cout << "\nStarting Web Server on port 8888..." << std::endl;
        DRSWebServer webServer(8888, &server);
        std::thread webServerThread([&webServer]()
                                    { webServer.run(); });
        webServerThread.detach();

        std::cout << "\n========== DRS Server Running ==========" << std::endl;
        std::cout << "DRS Server: Port 5353" << std::endl;
        std::cout << "Socket API: Port 5354 (for frontend)" << std::endl;
        std::cout << "Web Server: Port 8888 (HTTP)" << std::endl;
        if (drsStarted)
        {
            std::cout << "DRS Proxy: Port 5353 (UDP)" << std::endl;
        }
        std::cout << "Test zone: example.local" << std::endl;
        std::cout << "  - www.example.local -> 127.0.0.1" << std::endl;
        std::cout << "  - api.example.local -> 192.168.1.100" << std::endl;
        std::cout << "========================================\n"
                  << std::endl;

        std::cout << "Press Ctrl+C to stop..." << std::endl;
        std::cout << "TIP: Run with --with-lb flag to enable load balancing demo\n" << std::endl;

        while (server.isRunning())
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        server.stop();
        if (drsStarted)
        {
            server.stopDRSProxy();
        }
        if (socketStarted)
        {
            server.stopSocketAPI();
        }
    }

    return 0;
}
