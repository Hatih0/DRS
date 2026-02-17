# DRS Linux Version

Ce dossier contient une adaptation du projet DRS (Domain Resolution System) pour Linux.

## Principales adaptations pour Linux

### 1. Remplacement des scripts batch par des scripts shell
- ❌ `.bat` (Windows)
- ✅ `.sh` (Linux/Unix)

### 2. Changements dans le code C++
- Remplacement de `<winsock2.h>` par `<sys/socket.h>`, `<netinet/in.h>`, `<arpa/inet.h>`
- Remplacement de `<windows.h>` par `<pthread.h>` et `<unistd.h>`
- Remplacement de `WSAStartup()` et `WSACleanup()` - pas nécessaires sur Linux
- Utilisation de `pthread` pour les threads au lieu de `HANDLE`
- Utilisation de `close()` au lieu de `closesocket()`
- Compilation avec `g++` et `-pthread` au lieu de MSVC

### 3. Compilation

#### Backend C++
```bash
cd drs-backend
./compile.sh
cd build
./drs_server
```

Ou en utilisant CMake:
```bash
mkdir build
cd build
cmake ..
make
./drs_server
```

#### Frontend Java
```bash
cd drs-frontend
./compile.sh
cd src
java DRSManagerGUI
```

### 4. Scripts utilitaires

- `build_all.sh` - Compile le backend et le frontend
- `run_server.sh` - Compile et lance le serveur
- `run_gui.sh` - Compile et lance le GUI (en suppose que le serveur est lancé)

### 5. Structure du projet

```
drs_linux/
├── drs-backend/          # Serveur C++ (adapté pour Linux)
│   ├── include/          # En-têtes C++
│   ├── src/              # Sources C++
│   ├── build/            # Dossier de compilation
│   ├── compile.sh        # Script de compilation
│   └── CMakeLists.txt    # Pour compilation avec CMake
├── drs-frontend/         # GUI Java (multi-plateforme)
│   ├── src/              # Sources Java
│   └── compile.sh        # Script de compilation
├── drs-protocol/         # Documentation du protocole
│   └── DRS_PROTOCOL.md   # Spécification du protocole
├── drs-web-server/       # Serveur web (stub pour Linux)
├── webroot/              # Fichiers web statiques
│   └── example.local/    # Zone de test
├── build_all.sh          # Script de compilation complète
├── run_server.sh         # Script de lancement du serveur
└── run_gui.sh            # Script de lancement du GUI
```

### 6. Ports utilisés
- **5353 (UDP)** - DRS Proxy (résolution DNS)
- **5354 (TCP)** - Socket API (communication frontend/backend)
- **8080 (TCP)** - Web Server (serveur web HTTP)

### 7. Dépendances

#### Pour compiler le backend C++:
```bash
sudo apt-get install build-essential
```

#### Pour compiler le frontend Java:
```bash
sudo apt-get install default-jdk
```

#### Optionnel (pour jsoncpp):
```bash
sudo apt-get install libjsoncpp-dev
```

### 8. Démarrage

**Terminal 1 - Serveur:**
```bash
./run_server.sh
```

**Terminal 2 - GUI (après que le serveur soit démarré):**
```bash
./run_gui.sh
```

## Limitations et TODO

- [ ] Implémentation complète du serveur web HTTP
- [ ] Implémentation complète du proxy DNS UDP
- [ ] Prise en charge de la persistance JSON
- [ ] Support des requêtes récursives
- [ ] Tests unitaires

## Fichiers modifiés vs Windows

| Fichier | Windows | Linux |
|---------|---------|-------|
| Compilation backend | MSVC (cl.exe) | GCC (g++) |
| Scripts | .bat | .sh |
| En-têtes sockets | `<winsock2.h>` | `<sys/socket.h>` |
| Threads | HANDLE | pthread_t |
| Persistance | JSON (jsoncpp) | À implémenter |

## Notes importantes

- Assurez-vous que les ports 5353, 5354 et 8080 ne sont pas utilisés
- Les scripts .sh doivent avoir les permissions d'exécution
- Le serveur nécessite les privilèges root pour les ports < 1024

## Licence

Même licence que le projet original DRS
