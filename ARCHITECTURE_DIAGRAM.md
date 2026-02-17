# Architecture Visuelle - Load Balancing DRS

## 📊 Diagramme de Flux

```
┌──────────────────────────────────────────────────────────┐
│              CLIENT REQUESTS                             │
│         (DNS Queries / API Calls)                        │
└──────────────────┬───────────────────────────────────────┘
                   │
                   ▼
┌──────────────────────────────────────────────────────────┐
│          DRS SERVER (Port 5353)                          │
│                                                          │
│  • Main DNS Server                                       │
│  • API Socket Server (5354)                              │
│  • Web Server (80)                                       │
└──────────────┬─────────────────────────────────────────────┘
               │
               ▼
┌──────────────────────────────────────────────────────────┐
│          LOAD BALANCER CORE                              │
│                                                          │
│  ┌────────────────────────────────────────────────────┐  │
│  │ Strategy Selection                                 │  │
│  │  • Round Robin      [O(1)]                        │  │
│  │  • Least Conn       [O(n)]                        │  │
│  │  • Weighted RR      [O(n)]                        │  │
│  │  • IP Hash          [O(1)]                        │  │
│  │  • Random           [O(1)]                        │  │
│  └────────────────────────────────────────────────────┘  │
│                                                          │
│  ┌────────────────────────────────────────────────────┐  │
│  │ Server Selection Algorithm                         │  │
│  └────────────────────────────────────────────────────┘  │
│                                                          │
│  ┌────────────────────────────────────────────────────┐  │
│  │ Thread Safety                                      │  │
│  │  • pthread_mutex protecting server list           │  │
│  │  • Atomic operations                              │  │
│  └────────────────────────────────────────────────────┘  │
└──────────────┬─────────────────────────────────────────────┘
               │
               ├──────────────┬──────────────┬──────────────┐
               ▼              ▼              ▼              ▼
    ┌──────────────┐ ┌──────────────┐ ┌──────────────┐ ┌──────────────┐
    │ BACKEND SRV1 │ │ BACKEND SRV2 │ │ BACKEND SRV3 │ │ BACKEND SRV4 │
    │              │ │              │ │              │ │              │
    │ 192.168.1.10 │ │ 192.168.1.11 │ │ 192.168.1.12 │ │ 192.168.1.13 │
    │ Port: 8080   │ │ Port: 8080   │ │ Port: 8080   │ │ Port: 8080   │
    │              │ │              │ │              │ │              │
    │ Weight: 1    │ │ Weight: 2    │ │ Weight: 1    │ │ Weight: 1    │
    │ Status: ✓    │ │ Status: ✓    │ │ Status: ✗    │ │ Status: ✓    │
    └──────────────┘ └──────────────┘ └──────────────┘ └──────────────┘
```

## 🔄 Cycle de Vie d'une Requête

```
START
  │
  ├─ Requête reçue par DRSServer
  │
  ├─ Load Balancer.selectServer(clientIP)
  │
  ├─ Stratégie appliquée:
  │  ├─ Round Robin:      Index = (currentIndex++) % count
  │  ├─ Least Conn:       Sélect avec min(activeConnections)
  │  ├─ Weighted RR:      Select par poids aléatoire
  │  ├─ IP Hash:          Hash(clientIP) % count
  │  └─ Random:           rand() % count
  │
  ├─ Server.activeConnections++
  │
  ├─ Requête envoyée au serveur sélectionné
  │
  ├─ Traitement de la réponse
  │
  ├─ Server.activeConnections--
  │
  ├─ updateServerStats(success)
  │  ├─ totalRequests++
  │  └─ failedRequests++ (si echec)
  │
  └─ Reponse retournée au client
END
```

## 🏥 Cycle de Health Check

```
START (Thread séparé)
  │
  ├─ Attend healthCheckInterval (30s par défaut)
  │
  ├─ POUR CHAQUE serveur backend:
  │  │
  │  ├─ Tente connexion TCP
  │  │
  │  ├─ IF connexion réussit (timeout 2s)
  │  │  │
  │  │  ├─ IF previously UNHEALTHY:
  │  │  │  └─ Mark as HEALTHY
  │  │  │     Log: "Server X is now HEALTHY"
  │  │  │
  │  │  └─ Update lastHealthCheck= now()
  │  │
  │  └─ ELSE (connexion échoue)
  │     │
  │     ├─ IF previously HEALTHY:
  │     │  └─ Mark as UNHEALTHY
  │     │     Log: "Server X is now UNHEALTHY"
  │     │
  │     └─ Update lastHealthCheck= now()
  │
  └─ Retour à l'étape 2 (boucle continue)
END
```

## 📦 Structure des Données

```
┌─────────────────────────────────────┐
│      BackendServer Struct           │
├─────────────────────────────────────┤
│                                     │
│  string host                        │
│  uint16_t port                      │
│  uint16_t weight                    │
│  bool isHealthy                     │
│  int activeConnections              │
│  time_point lastHealthCheck         │
│  uint32_t totalRequests             │
│  uint32_t failedRequests            │
│                                     │
│  Size: ~150 bytes                   │
└─────────────────────────────────────┘
           │
           │ Vector of
           ▼
┌─────────────────────────────────────┐
│    DRSLoadBalancer Class            │
├─────────────────────────────────────┤
│                                     │
│  backendServers[]                   │
│  strategy                           │
│  currentIndex                       │
│  pthread_mutex_t                    │
│  pthread_t healthCheckThread        │
│  healthCheckRunning                 │
│  healthCheckInterval                │
│                                     │
│  Methods:                           │
│  • selectServer()                   │
│  • addBackendServer()               │
│  • removeBackendServer()            │
│  • startHealthChecks()              │
│  • stopHealthChecks()               │
│  • updateServerStats()              │
│  • getLoadBalancerStats()           │
│                                     │
└─────────────────────────────────────┘
           │
           │ Member of
           ▼
┌─────────────────────────────────────┐
│      DRSServer Class                │
├─────────────────────────────────────┤
│                                     │
│  loadBalancer*                      │
│  loadBalancingEnabled               │
│  port                               │
│  running                            │
│  zones                              │
│  ... (autres membres)               │
│                                     │
│  Methods (new):                     │
│  • enableLoadBalancing()            │
│  • disableLoadBalancing()           │
│  • addBackendServer()               │
│  • removeBackendServer()            │
│  • setLoadBalancingStrategy()       │
│  • startHealthChecks()              │
│  • stopHealthChecks()               │
│  • getLoadBalancerStats()           │
│                                     │
└─────────────────────────────────────┘
```

## 🎯 Matrix de Sélection Serveur

### Round Robin
```
Request 1 → Server 1
Request 2 → Server 2
Request 3 → Server 3
Request 4 → Server 1
Request 5 → Server 2
...
Pattern: Cyclique
```

### Least Connections
```
Server 1: 5 connections
Server 2: 2 connections  ← Sélectionné
Server 3: 8 connections

Request → Server 2
```

### Weighted Round Robin (Weights: 1, 2, 1)
```
Distribution: 25%, 50%, 25%

Requests sur 100:
Server 1: ~25 requêtes
Server 2: ~50 requêtes
Server 3: ~25 requêtes
```

### IP Hash
```
Client 192.168.1.100 → hash=XXX → XXX % 3 = 0 → Server 1
Client 192.168.1.100 → hash=XXX → XXX % 3 = 0 → Server 1 (ALWAYS)
Client 192.168.1.101 → hash=YYY → YYY % 3 = 1 → Server 2
```

### Random
```
Request 1 → Random → Server 2
Request 2 → Random → Server 1
Request 3 → Random → Server 3
Request 4 → Random → Server 2
...
Pattern: Aléatoire
```

## 📡 Interaction avec DRSServer

```
┌────────────────────────────────┐
│      client.c                  │
│   DNS Query or API Call        │
└────────────────┬───────────────┘
                 │
                 ▼
      ┌──────────────────────┐
      │  DRSServer.start()   │
      │  DRSServer.startDRSProxy()
      │  DRSServer.startSocketAPI()
      └──────────────────────┘
                 │
                 ▼
      ┌──────────────────────────────┐
      │ enableLoadBalancing()         │
      │  Create DRSLoadBalancer*      │
      │  Set strategy                 │
      └──────────────────────────────┘
                 │
                 ▼
      ┌──────────────────────────────┐
      │ addBackendServer()            │
      │  Server1, Server2, Server3... │
      └──────────────────────────────┘
                 │
                 ▼
      ┌──────────────────────────────┐
      │ startHealthChecks()           │
      │  pthread_create()             │
      │  Health check loop running    │
      └──────────────────────────────┘
                 │
                 ▼
      ┌──────────────────────────────┐
      │ Serveur prêt                  │
      │ Load Balancing actif          │
      │ Health checks en cours        │
      └──────────────────────────────┘
```

## 🧵 Threading Model

```
┌─────────────────────────────────────────┐
│         Main Thread                     │
│                                         │
│  • accepte les requêtes                 │
│  • appelle selectServer()               │
│  • traite les réponses                  │
│  • gère les contrôles                   │
└────────┬────────────────────────────────┘
         │
         │ Creates
         ▼
┌─────────────────────────────────────────┐
│      Health Check Thread                │
│                                         │
│  • vérifie la santé des serveurs        │
│  • met à jour les statuts               │
│  • s'exécute indépendamment             │
└─────────────────────────────────────────┘

        Synchronization via:
        pthread_mutex_t serversMutex
```

## 💾 Structure des Fichiers

```
drs-backend/
├── include/
│   ├── DRSServer.h (MODIFIÉ)
│   ├── DRSLoadBalancer.h (NOUVEAU)
│   └── DRSWebServer.h
├── src/
│   ├── DRSServer.cpp (MODIFIÉ)
│   ├── DRSLoadBalancer.cpp (NOUVEAU)
│   ├── test_load_balancer.cpp (NOUVEAU)
│   ├── main.cpp (MODIFIÉ)
│   └── ... autres fichiers
├── build/
│   ├── config.json (NOUVEAU)
│   └── compile.sh
└── CMakeLists.txt (MODIFIÉ)

Project root/
├── LOAD_BALANCING.md (NOUVEAU)
├── LOAD_BALANCING_INTEGRATION.md (NOUVEAU)
├── QUICKSTART_LOADBALANCING.md (NOUVEAU)
├── SUMMARY_LOADBALANCING.md (NOUVEAU)
└── build_with_lb.sh (NOUVEAU)
```

## 🔒 Thread Safety Implementation

```
┌─────────────────────────────────────────────┐
│    Shared Resource: backendServers[]        │
└─────────────────────────────────────────────┘
           ▲
           │
      Protected By
           │
           ▼
┌─────────────────────────────────────────────┐
│      pthread_mutex_t serversMutex           │
└─────────────────────────────────────────────┘
           │
           ├─ selectServer()
           │   └─ pthread_mutex_lock()
           │      ... access shared data ...
           │      pthread_mutex_unlock()
           │
           ├─ addBackendServer()
           │   └─ pthread_mutex_lock()
           │      ... modify shared data ...
           │      pthread_mutex_unlock()
           │
           ├─ removeBackendServer()
           │   └─ pthread_mutex_lock()
           │      ... modify shared data ...
           │      pthread_mutex_unlock()
           │
           └─ updateServerStats()
               └─ pthread_mutex_lock()
                  ... modify shared data ...
                  pthread_mutex_unlock()
```

## ⚙️ Configuration Flow

```
main.cpp
  │
  ├─ DRSServer server(5353)
  │
  ├─ server.start()
  │
  ├─ server.enableLoadBalancing(ROUND_ROBIN)
  │
  ├─ server.addBackendServer("api1", 8080, 1)
  ├─ server.addBackendServer("api2", 8080, 2)
  ├─ server.addBackendServer("api3", 8080, 1)
  │
  ├─ server.setHealthCheckInterval(30)
  │
  ├─ server.startHealthChecks()
  │
  ├─ server.startDRSProxy()
  ├─ server.startSocketAPI()
  │
  └─ Event Loop:
     │
     ├─ Request reçue
     │
     ├─ selectServer(clientIP) → BackendServer*
     │
     ├─ Process requête
     │
     ├─ updateServerStats(success)
     │
     └─ Répondre au client
```

## 📈 Scalability Matrix

```
┌──────────┬──────────┬────────────┬─────────────┐
│ Feature  │ 10 Srv   │ 100 Srv    │ 1000 Srv    │
├──────────┼──────────┼────────────┼─────────────┤
│ RR       │ O(1)     │ O(1)       │ O(1)        │
│ LC       │ O(10)    │ O(100)     │ O(1000)     │
│ Weighted │ O(10)    │ O(100)     │ O(1000)     │
│ Hash     │ O(1)     │ O(1)       │ O(1)        │
│ Memory   │ 1.5KB    │ 15KB       │ 150KB       │
└──────────┴──────────┴────────────┴─────────────┘
```

---

**Cette architecture vous permet de:**
- ✅ Distribuer les charges efficacement
- ✅ Maintenir la haute disponibilité
- ✅ Monitorer la santé en temps réel
- ✅ Adapter à vos besoins
- ✅ Scaler horizontalement
