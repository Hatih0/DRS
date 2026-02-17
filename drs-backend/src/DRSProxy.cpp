#include "DRSServer.h"
#include <iostream>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>


std::string DRSServer::decodeDRSQuery(const std::string &data, uint16_t &outRequestId,
                                      std::string &outDomainName, uint16_t &outRecordType)
{
    if (data.length() < 12)
    {
        return "ERROR:Invalid DNS query (too short)";
    }

    // Lire le Transaction ID (2 premiers octets)
    outRequestId = (static_cast<uint8_t>(data[0]) << 8) | static_cast<uint8_t>(data[1]);

    // Décoder le nom de domaine à partir de l'octet 12
    // Format DNS : chaque label est précédé de sa longueur
    // Exemple: 3www5alan2gg0 => www.alan.gg
    outDomainName = "";
    size_t pos = 12;
    while (pos < data.length())
    {
        uint8_t labelLen = static_cast<uint8_t>(data[pos]);
        if (labelLen == 0)
        {
            pos++;
            break;
        }
        if (!outDomainName.empty())
            outDomainName += ".";
        pos++;
        if (pos + labelLen > data.length())
            return "ERROR:Invalid DNS domain name";
        outDomainName += data.substr(pos, labelLen);
        pos += labelLen;
    }

    // Lire le type de requête (2 octets après le nom)
    if (pos + 2 <= data.length())
    {
        outRecordType = (static_cast<uint8_t>(data[pos]) << 8) | static_cast<uint8_t>(data[pos + 1]);
    }
    else
    {
        outRecordType = 1; // Type A par défaut
    }

    return "OK";
}

// ========== Encodage de la réponse DNS standard (RFC 1035) ==========

std::string DRSServer::encodeDRSResponse(const std::vector<DRSRecord> &records, uint16_t requestId)
{
    std::string response;

    // --- Header DNS (12 octets) ---
    // Transaction ID
    response += static_cast<char>((requestId >> 8) & 0xFF);
    response += static_cast<char>(requestId & 0xFF);

    // Flags : QR=1 (réponse), Opcode=0, AA=1 (authoritative), TC=0, RD=1, RA=1, RCODE=0
    response += static_cast<char>(0x85); // 10000101
    response += static_cast<char>(0x80); // 10000000

    // QDCOUNT (1 question)
    response += static_cast<char>(0x00);
    response += static_cast<char>(0x01);

    // ANCOUNT (nombre de réponses)
    uint16_t ancount = records.size();
    response += static_cast<char>((ancount >> 8) & 0xFF);
    response += static_cast<char>(ancount & 0xFF);

    // NSCOUNT (0)
    response += static_cast<char>(0x00);
    response += static_cast<char>(0x00);

    // ARCOUNT (0)
    response += static_cast<char>(0x00);
    response += static_cast<char>(0x00);

    return response;
}

// ========== Encoder un nom de domaine au format DNS ==========

static std::string encodeDNSName(const std::string &domain)
{
    std::string encoded;
    size_t start = 0;
    while (start < domain.length())
    {
        size_t dotPos = domain.find('.', start);
        if (dotPos == std::string::npos)
            dotPos = domain.length();
        uint8_t labelLen = dotPos - start;
        encoded += static_cast<char>(labelLen);
        encoded += domain.substr(start, labelLen);
        start = dotPos + 1;
    }
    encoded += static_cast<char>(0); // Terminaison
    return encoded;
}

// ========== Traitement de la requête DNS ==========

void DRSServer::handleDRSRequest(const std::string &request, const std::string &clientAddr, int clientPort)
{
    uint16_t requestId = 0;
    std::string domainName;
    uint16_t recordType = 255;

    std::string result = decodeDRSQuery(request, requestId, domainName, recordType);
    if (result != "OK")
    {
        std::cout << "DNS decode error: " << result << " from " << clientAddr << ":" << clientPort << std::endl;
        return;
    }

    // Extraire le sous-domaine et la zone
    // www.alan.gg -> sous-domaine=www, zone=alan.gg
    std::string subdomain;
    std::string zoneName;
    size_t firstDot = domainName.find('.');
    if (firstDot != std::string::npos)
    {
        subdomain = domainName.substr(0, firstDot);
        zoneName = domainName.substr(firstDot + 1);
    }
    else
    {
        zoneName = domainName;
    }

    // Chercher les records dans la zone
    std::vector<DRSRecord> matchedRecords;
    auto zoneIt = zones.find(zoneName);
    
    std::cout << "  -> Subdomain: '" << subdomain << "', Zone: '" << zoneName << "', Type: " << recordType << std::endl;
    std::cout << "  -> Zones disponibles: ";
    for (const auto &z : zones) {
        std::cout << "'" << z.first << "' ";
    }
    std::cout << std::endl;
    
    if (zoneIt != zones.end())
    {
        std::cout << "  -> Zone trouvée! Records dans la zone: " << zoneIt->second.records.size() << std::endl;
        for (const auto &record : zoneIt->second.records)
        {
            std::cout << "  -> Record: name='" << record.name << "' type=" << record.type << " value='" << record.value << "'" << std::endl;
            if ((record.name == subdomain || subdomain.empty()) &&
                (recordType == 255 || record.type == recordType))
            {
                matchedRecords.push_back(record);
            }
        }
    }
    else
    {
        std::cout << "  -> Zone '" << zoneName << "' NON trouvée!" << std::endl;
    }

    std::cout << "DNS Query: " << domainName << " (type " << recordType << ") from "
              << clientAddr << ":" << clientPort << " -> " << matchedRecords.size() << " records" << std::endl;

    // --- Construire la réponse DNS complète ---
    std::string response = encodeDRSResponse(matchedRecords, requestId);

    // --- Section Question (copier la question originale) ---
    response += encodeDNSName(domainName);
    // Type
    response += static_cast<char>((recordType >> 8) & 0xFF);
    response += static_cast<char>(recordType & 0xFF);
    // Class IN
    response += static_cast<char>(0x00);
    response += static_cast<char>(0x01);

    // --- Section Answer ---
    for (const auto &record : matchedRecords)
    {
        // Nom (pointeur vers la question pour compression DNS : 0xC00C)
        response += static_cast<char>(0xC0);
        response += static_cast<char>(0x0C);

        // Type
        response += static_cast<char>((record.type >> 8) & 0xFF);
        response += static_cast<char>(record.type & 0xFF);

        // Class
        response += static_cast<char>((record.dnsClass >> 8) & 0xFF);
        response += static_cast<char>(record.dnsClass & 0xFF);

        // TTL (4 octets)
        response += static_cast<char>((record.ttl >> 24) & 0xFF);
        response += static_cast<char>((record.ttl >> 16) & 0xFF);
        response += static_cast<char>((record.ttl >> 8) & 0xFF);
        response += static_cast<char>(record.ttl & 0xFF);

        // RDATA
        if (record.type == 1)
        {
            // Type A : adresse IPv4 (4 octets)
            response += static_cast<char>(0x00);
            response += static_cast<char>(0x04); // RDLENGTH = 4

            // Parser l'IP
            unsigned int a, b, c, d;
            sscanf(record.value.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d);
            response += static_cast<char>(a);
            response += static_cast<char>(b);
            response += static_cast<char>(c);
            response += static_cast<char>(d);
        }
        else
        {
            // Autres types : encoder comme texte
            uint16_t rdlen = record.value.length();
            response += static_cast<char>((rdlen >> 8) & 0xFF);
            response += static_cast<char>(rdlen & 0xFF);
            response += record.value;
        }
    }

    // La réponse est stockée dans 'response', elle sera envoyée par le thread appelant
    // On stocke temporairement la réponse pour l'envoyer
    lastDNSResponse = response;
}

// ========== Fonction helper pour créer un socket UDP et écouter ==========

static int createUDPSocket(uint16_t port)
{
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0)
        return -1;

    int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("0.0.0.0");
    addr.sin_port = htons(port);

    if (bind(sock, (sockaddr *)&addr, sizeof(addr)) < 0)
    {
        close(sock);
        return -1;
    }

    return sock;
}

// ========== Thread d'écoute pour un socket UDP ==========

void DRSServer::listenOnSocket(int sock, const std::string &label)
{
    char buffer[512];
    sockaddr_in clientAddr;
    socklen_t clientAddrLen;

    while (drsProxyRunning)
    {
        clientAddrLen = sizeof(clientAddr);
        ssize_t recvLen = recvfrom(sock, buffer, sizeof(buffer), 0,
                                   (sockaddr *)&clientAddr, &clientAddrLen);
        if (recvLen > 0)
        {
            std::string query(buffer, recvLen);
            std::string clientIP = inet_ntoa(clientAddr.sin_addr);
            int clientPort = ntohs(clientAddr.sin_port);

            handleDRSRequest(query, clientIP, clientPort);

            // Envoyer la réponse au client
            if (!lastDNSResponse.empty())
            {
                sendto(sock, lastDNSResponse.c_str(), lastDNSResponse.length(), 0,
                       (sockaddr *)&clientAddr, clientAddrLen);
                lastDNSResponse.clear();
            }
        }
    }
    close(sock);
}

bool DRSServer::startDRSProxy()
{
    if (drsProxyRunning)
        return false;

    // Socket principal sur le port 5353 (DRS)
    int drsSocket = createUDPSocket(5353);
    if (drsSocket < 0)
    {
        std::cerr << "DRS Bind failed - Port 5353 may be in use" << std::endl;
        return false;
    }

    drsProxyRunning = true;
    std::cout << "DRS Proxy started on port 5353 (UDP)" << std::endl;

    // Lancer le thread d'écoute sur le port 5353
    std::thread([this, drsSocket]()
                { listenOnSocket(drsSocket, "DRS:5353"); })
        .detach();

    // Socket secondaire sur le port 53 (DNS standard) pour les navigateurs
    int dnsSocket = createUDPSocket(53);
    if (dnsSocket >= 0)
    {
        std::cout << "DRS Proxy also listening on port 53 (DNS standard)" << std::endl;
        std::thread([this, dnsSocket]()
                    { listenOnSocket(dnsSocket, "DNS:53"); })
            .detach();
    }
    else
    {
        std::cout << "Note: Could not bind port 53 (requires root). Use port 5353 only." << std::endl;
    }

    return true;
}

void DRSServer::stopDRSProxy()
{
    drsProxyRunning = false;
    std::cout << "DRS Proxy stopped" << std::endl;
}

bool DRSServer::isDRSProxyRunning() const
{
    return drsProxyRunning;
}
