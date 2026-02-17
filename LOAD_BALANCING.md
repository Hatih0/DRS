# Load Balancing pour DRS (Domain Resolution System)

## Vue d'ensemble

Le système de load balancing du DRS permet de distribuer les requêtes DNS entre plusieurs serveurs backend. Cette fonctionnalité est essentielle pour :

- **Haute disponibilité** : Les requêtes sont redirigées vers les serveurs sains
- **Distribution de charge** : La charge est équilibrée entre les serveurs disponibles
- **Monitoring** : Vérification régulière de la santé des serveurs
- **Scalabilité** : Ajout/suppression facile de serveurs backend

## Stratégies de Load Balancing

### 1. **Round Robin (Par défaut)**
Distribution circulaire simple. Chaque serveur reçoit les requêtes à tour de rôle.

```cpp
LoadBalancingStrategy::ROUND_ROBIN
```

**Cas d'usage** : Serveurs de capacité similaire.

### 2. **Least Connections**
Les requêtes sont envoyées au serveur ayant le moins de connexions actives.

```cpp
LoadBalancingStrategy::LEAST_CONNECTIONS
```

**Cas d'usage** : Requêtes de durée variable ou serveurs avec capacités différentes.

### 3. **Weighted Round Robin**
Distribution circulaire pondérée. Chaque serveur a un poids (1-100).

```cpp
LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN
```

**Cas d'usage** : Serveurs de puissance différente (certains serveurs reçoivent plus de requêtes).

### 4. **IP Hash**
Les requêtes du même client IP sont toujours envoyées au même serveur.

```cpp
LoadBalancingStrategy::IP_HASH
```

**Cas d'usage** : Nécessité de session persistante.

### 5. **Random**
Sélection aléatoire d'un serveur sain.

```cpp
LoadBalancingStrategy::RANDOM
```

**Cas d'usage** : Distribution simple et aléatoire.

## Utilisation

### Initialisation du Load Balancer

```cpp
#include "DRSServer.h"

DRSServer server(5353);
server.start();

// Activer le load balancer avec Round Robin
server.enableLoadBalancing(LoadBalancingStrategy::ROUND_ROBIN);
```

### Ajouter des Serveurs Backend

```cpp
// Ajouter un serveur avec poids par défaut (1)
server.addBackendServer("192.168.1.10", 8080);

// Ajouter un serveur avec un poids spécifique (pour Weighted Round Robin)
server.addBackendServer("192.168.1.11", 8080, 2);  // Poids doublé
server.addBackendServer("192.168.1.12", 8080, 1);
```

### Démarrer les Vérifications de Santé

```cpp
// Les health checks vérifient régulièrement si les serveurs sont accessibles
server.startHealthChecks();

// Arrêter les health checks
server.stopHealthChecks();
```

### Changer de Stratégie

```cpp
// Changer vers Least Connections
server.setLoadBalancingStrategy(LoadBalancingStrategy::LEAST_CONNECTIONS);
```

### Consulter les Statistiques

```cpp
std::string stats = server.getLoadBalancerStats();
std::cout << stats << std::endl;
```

### Retirer un Serveur Backend

```cpp
server.removeBackendServer("192.168.1.10", 8080);
```

## Exemple Complet

```cpp
#include "DRSServer.h"
#include <iostream>
#include <thread>
#include <chrono>

int main()
{
    DRSServer server(5353);
    server.start();

    // Charger les données
    server.loadFromFile("drs_data.json");

    // === Initialiser le Load Balancer ===
    std::cout << "Initializing Load Balancer..." << std::endl;
    
    if (server.enableLoadBalancing(LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN))
    {
        std::cout << "Load Balancer enabled!" << std::endl;
    }

    // Ajouter des serveurs backend
    std::cout << "Adding backend servers..." << std::endl;
    server.addBackendServer("api-server-1.local", 8080, 1);
    server.addBackendServer("api-server-2.local", 8080, 2);  // Serveur plus puissant
    server.addBackendServer("api-server-3.local", 8080, 1);

    // Démarrer les health checks
    server.startHealthChecks();

    // Démarrer les services du serveur
    server.startDRSProxy();
    server.startSocketAPI();

    std::cout << "\n========== Server Running with Load Balancing ==========" << std::endl;
    std::cout << "Press Ctrl+C to stop...\n" << std::endl;

    // Afficher les statistiques toutes les 30 secondes
    int counter = 0;
    while (server.isRunning())
    {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
        counter++;
        if (counter % 3 == 0)
        {
            std::cout << "\n--- Load Balancer Statistics ---" << std::endl;
            std::cout << server.getLoadBalancerStats() << std::endl;
        }
    }

    // Arrêter proprement
    server.stopHealthChecks();
    server.stopDRSProxy();
    server.stopSocketAPI();
    server.stop();

    return 0;
}
```

## Exemple de Sortie de Statistiques

```
=== Load Balancer Statistics ===
Strategy: Weighted Round Robin
Total Backend Servers: 3
Healthy Servers: 3
Health Check Running: Yes

Server 1: 192.168.1.10:8080
  Status: HEALTHY
  Weight: 1
  Active Connections: 5
  Total Requests: 1520
  Failed Requests: 3
  Success Rate: 99.80%

Server 2: 192.168.1.11:8080
  Status: HEALTHY
  Weight: 2
  Active Connections: 12
  Total Requests: 3040
  Failed Requests: 5
  Success Rate: 99.84%

Server 3: 192.168.1.12:8080
  Status: HEALTHY
  Weight: 1
  Active Connections: 4
  Total Requests: 1520
  Failed Requests: 2
  Success Rate: 99.87%
```

## Health Checks

Les health checks fonctionnent comme suit :

1. **Intervalle configurable** : Par défaut 30 secondes (configurable de 5 à 300 secondes)
2. **Test de connexion** : Tentative de connexion TCP au serveur
3. **Timeout** : Timeout de 2 secondes pour chaque test
4. **Statut** : Mise à jour automatique du statut du serveur (HEALTHY/UNHEALTHY)
5. **Résilience** : Les serveurs malsains sont redirigés lorsqu'ils retrouvent la santé

```cpp
// Configurer l'intervalle des health checks (en secondes)
// Valeurs valides: 5 à 300 secondes
server.setHealthCheckInterval(60);  // Check toutes les 60 secondes
```

## Structure des Serveurs Backend

```cpp
struct BackendServer
{
    std::string host;                    // Adresse IP ou hostname
    uint16_t port;                       // Port du serveur
    uint16_t weight;                     // Poids (1-100)
    bool isHealthy;                      // État de santé
    int activeConnections;               // Connexions actives
    std::chrono::system_clock::time_point lastHealthCheck;
    uint32_t totalRequests;              // Total requêtes traitées
    uint32_t failedRequests;             // Requêtes échouées
};
```

## Métadonnées de Compilation

Pour compiler avec le support de load balancing, le CMakeLists.txt inclut automatiquement `DRSLoadBalancer.cpp`.

```cmake
set(SOURCES
    src/DRSServer.cpp
    src/DRSLoadBalancer.cpp  # Nouveau fichier
    src/main.cpp
)
```

## Exécuter la Démo de Load Balancing

```bash
# Mode normal
./drs_server

# Mode avec démo de load balancing
./drs_server --with-lb
# ou
./drs_server -lb
```

## Thread Safety

Le load balanceur utilise des mutexes pour assurer la thread safety :

- `pthread_mutex` pour protéger l'accès à la liste des serveurs
- Les opérations d'accès sont atomiques
- Les health checks s'exécutent dans un thread séparé

## Performance

- **Overhead minimal** : Le load balancing ajoute un faible overhead
- **Scalabilité** : Support de dizaines/centaines de serveurs
- **Latence** : Selection du serveur en O(n) pour la plupart des stratégies
- **Mémoire** : ~150 bytes par serveur backend

## Gestion des Erreurs

Les erreurs réseau sont gérées gracieusement :

```cpp
// Si un serveur échoue, il sera marqué comme malsain
// Les requêtes sont redirigées vers les serveurs sains
// Le serveur redevient sain dès qu'il répond

// Vérifier le nombre de serveurs sains
int healthyCount = server.getHealthyServerCount();
```

## Considérations de Sécurité

1. **Validation** : Validez les adresses IP avant d'ajouter des serveurs
2. **Authentification** : Configurez l'authentification sur les serveurs backend
3. **Timeout** : Les health checks ont un timeout pour éviter les blocages
4. **Isolation** : Les serveurs backend doivent être sur le même réseau ou sécurisés

## Dépannage

**Problème** : Les serveurs sont marqués comme malsains
- Vérifiez la connectivité réseau
- Vérifiez que les serveurs backend écoutent sur le port correct
- Ajustez le timeout/intervalle des health checks

**Problème** : Les requêtes ne sont pas distribuées équitablement
- Vérifiez la stratégie configurable
- Vérifiez les poids pour Weighted Round Robin
- Consultez les statistiques

**Problème** : Performances dégradées
- Limitez le nombre de health checks
- Utilisez une stratégie plus simple (Round Robin)
- Vérifiez les capacités des serveurs backend
