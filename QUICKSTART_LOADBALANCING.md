# Load Balancing - Guide de Démarrage Rapide

## Installation en 5 Minutes

### 1. Vérifier les fichiers ajoutés

Les fichiers suivants ont été ajoutés au projet :

```
✓ drs-backend/include/DRSLoadBalancer.h
✓ drs-backend/src/DRSLoadBalancer.cpp
✓ drs-backend/src/test_load_balancer.cpp
✓ drs-backend/build/config.json
✓ LOAD_BALANCING.md
✓ build_with_lb.sh
```

### 2. Compiler le projet

```bash
# Aller dans le répertoire backend
cd drs-backend/build

# Compiler
cmake ..
make

# Ou utiliser le script fourni
./compile.sh
```

### 3. Exécuter les tests

```bash
# Exécuter la suite de tests du load balancer
./test_load_balancer

# Vous verrez 6 scénarios de test s'exécuter avec résultats détaillés
```

### 4. Démarrer le serveur avec Load Balancing

```bash
# Mode démo avec load balancing
./drs_server --with-lb

# Mode normal (sans load balancing)
./drs_server
```

## Utilisation Simple

### Code Minimum

```cpp
#include "DRSServer.h"

int main()
{
    DRSServer server(5353);
    server.start();
    
    // Activer le load balancer
    server.enableLoadBalancing(LoadBalancingStrategy::ROUND_ROBIN);
    
    // Ajouter des serveurs backend
    server.addBackendServer("192.168.1.10", 8080);
    server.addBackendServer("192.168.1.11", 8080);
    server.addBackendServer("192.168.1.12", 8080);
    
    // Démarrer la vérification de santé
    server.startHealthChecks();
    
    // Afficher les statistiques
    std::cout << server.getLoadBalancerStats() << std::endl;
    
    // Le serveur distribue maintenant les requêtes !
    
    return 0;
}
```

## Cas d'Usage Courants

### Cas 1: 3 serveurs identiques (Round Robin)

```cpp
server.enableLoadBalancing(LoadBalancingStrategy::ROUND_ROBIN);
server.addBackendServer("api1.local", 8080);
server.addBackendServer("api2.local", 8080);
server.addBackendServer("api3.local", 8080);
server.startHealthChecks();
```

### Cas 2: Serveurs de capacité différente (Weighted)

```cpp
server.enableLoadBalancing(LoadBalancingStrategy::WEIGHTED_ROUND_ROBIN);
server.addBackendServer("powerful-server", 8080, 2);  // 50% du trafic
server.addBackendServer("normal-server", 8080, 1);   // 50% du trafic
```

### Cas 3: Session persistante (IP Hash)

```cpp
server.enableLoadBalancing(LoadBalancingStrategy::IP_HASH);
server.addBackendServer("api1.local", 8080);
server.addBackendServer("api2.local", 8080);
// Même client IP → même serveur
```

### Cas 4: Requêtes de durée variable (Least Connections)

```cpp
server.enableLoadBalancing(LoadBalancingStrategy::LEAST_CONNECTIONS);
server.addBackendServer("api1.local", 8080);
server.addBackendServer("api2.local", 8080);
server.addBackendServer("api3.local", 8080);
// Requêtes vers le serveur le moins chargé
```

## Monitorer l'État

```cpp
// Afficher les statistiques
std::cout << server.getLoadBalancerStats() << std::endl;

// Vérifier si le load balancing est actif
if (server.isLoadBalancingEnabled())
{
    std::cout << "Load balancer is active" << std::endl;
}

// Obtenir la liste des serveurs
const auto &servers = server.getBackendServers();
std::cout << "Total servers: " << servers.size() << std::endl;
```

## Commandes Principales

```cpp
// Configuration
server.enableLoadBalancing(strategy);           // Activer
server.disableLoadBalancing();                  // Désactiver
server.setLoadBalancingStrategy(strategy);      // Changer la stratégie

// Serveurs backend
server.addBackendServer(host, port, weight);    // Ajouter
server.removeBackendServer(host, port);         // Retirer

// Health checks
server.startHealthChecks();                     // Démarrer
server.stopHealthChecks();                      // Arrêter

// Monitoring
server.getLoadBalancerStats();                  // Statistiques
server.getBackendServers();                     // Liste des serveurs
```

## Dépannage Rapide

| Problème | Solution |
|----------|----------|
| Aucun serveur sélectionné | Vérifier connexion réseau, vérifier port |
| Serveurs marqués "UNHEALTHY" | Vérifier que les serveurs écoutent |
| Distribution inégale | Vérifier les poids (Weighted) |
| Compilation échoue | Vérifier que DRSLoadBalancer.cpp est inclus |

## Architecture Rapide

```
Client Request
    ↓
DRS Server (5353)
    ↓
Load Balancer
    ↓ (selon la stratégie)
Backend Pool
    ├─ Server 1 (HEALTHY)
    ├─ Server 2 (HEALTHY)
    └─ Server 3 (UNHEALTHY - ignoré)
    ↓
Response
    ↓
Client
```

## Prochaines Étapes

1. **Lire** [LOAD_BALANCING.md](LOAD_BALANCING.md) pour la documentation complète
2. **Consulter** [LOAD_BALANCING_INTEGRATION.md](LOAD_BALANCING_INTEGRATION.md) pour les détails techniques
3. **Exécuter** `test_load_balancer` pour voir tous les scénarios
4. **Adapter** à vos besoins spécifiques

## Support

Pour les questions ou problèmes :
- Consultez la documentation dans `LOAD_BALANCING.md`
- Examinez les tests dans `test_load_balancer.cpp`
- Vérifiez l'implémentation dans `DRSLoadBalancer.cpp`

## Résumé

✅ Load balancer intégré au DRS
✅ 5 stratégies différentes
✅ Health checks automatiques  
✅ API simple et intuitive
✅ Thread-safe
✅ Production-ready

Commencez dès maintenant avec :
```bash
./drs_server --with-lb
```
