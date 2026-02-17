#include "DRSServer.h"
#include <iostream>
#include <fstream>
#include <sstream>

bool DRSServer::saveToFile(const std::string &filename)
{
    std::ofstream outFile(filename);
    if (!outFile.is_open())
    {
        std::cerr << "Failed to open " << filename << " for writing" << std::endl;
        return false;
    }

    for (const auto &zone : zones)
    {
        outFile << "[ZONE]" << std::endl;
        outFile << "name=" << zone.first << std::endl;
        outFile << "active=" << (zone.second.isActive ? "true" : "false") << std::endl;

        for (const auto &record : zone.second.records)
        {
            outFile << "[RECORD]" << std::endl;
            outFile << "name=" << record.name << std::endl;
            outFile << "type=" << record.type << std::endl;
            outFile << "class=" << record.dnsClass << std::endl;
            outFile << "ttl=" << record.ttl << std::endl;
            outFile << "value=" << record.value << std::endl;
            outFile << "priority=" << record.priority << std::endl;
        }

        auto it = zoneWebPaths.find(zone.first);
        if (it != zoneWebPaths.end())
        {
            outFile << "[WEBPATH]" << std::endl;
            outFile << "zone=" << zone.first << std::endl;
            outFile << "path=" << it->second << std::endl;
        }
    }

    outFile.close();
    std::cout << "Data saved to " << filename << std::endl;
    return true;
}

bool DRSServer::loadFromFile(const std::string &filename)
{
    std::ifstream inFile(filename);
    if (!inFile.is_open())
    {
        std::cout << "File not found: " << filename << std::endl;
        return false;
    }

    zones.clear();
    zoneWebPaths.clear();

    std::string line;
    std::string currentZoneName;
    DRSZone currentZone;
    bool inZone = false;
    bool inRecord = false;
    bool inWebPath = false;
    DRSRecord currentRecord;
    std::string webPathZone;

    while (std::getline(inFile, line))
    {
        if (line.empty() || line[0] == ';')
            continue;

        if (line == "[ZONE]")
        {
            // Sauvegarder le record en cours si besoin
            if (inRecord && inZone)
            {
                currentZone.records.push_back(currentRecord);
                inRecord = false;
            }
            // Sauvegarder la zone précédente
            if (inZone && !currentZoneName.empty())
            {
                zones[currentZoneName] = currentZone;
            }
            inZone = true;
            inRecord = false;
            inWebPath = false;
            currentZoneName = "";
            currentZone = DRSZone();
            currentZone.records.clear();
            currentZone.isActive = true;
        }
        else if (line == "[RECORD]")
        {
            // Sauvegarder le record précédent si besoin
            if (inRecord && inZone)
            {
                currentZone.records.push_back(currentRecord);
            }
            inRecord = true;
            inWebPath = false;
            currentRecord = DRSRecord();
            currentRecord.name = "";
            currentRecord.type = 1;
            currentRecord.dnsClass = 1;
            currentRecord.ttl = 3600;
            currentRecord.value = "";
            currentRecord.priority = 0;
        }
        else if (line == "[WEBPATH]")
        {
            // Sauvegarder le record en cours si besoin
            if (inRecord && inZone)
            {
                currentZone.records.push_back(currentRecord);
                inRecord = false;
            }
            inWebPath = true;
            inRecord = false;
            webPathZone = "";
        }
        else if (inRecord)
        {
            // Lire les champs du record
            if (line.find("name=") == 0)
                currentRecord.name = line.substr(5);
            else if (line.find("type=") == 0)
                currentRecord.type = std::stoi(line.substr(5));
            else if (line.find("class=") == 0)
                currentRecord.dnsClass = std::stoi(line.substr(6));
            else if (line.find("ttl=") == 0)
                currentRecord.ttl = std::stoi(line.substr(4));
            else if (line.find("value=") == 0)
                currentRecord.value = line.substr(6);
            else if (line.find("priority=") == 0)
                currentRecord.priority = std::stoi(line.substr(9));
        }
        else if (inWebPath)
        {
            if (line.find("zone=") == 0)
                webPathZone = line.substr(5);
            else if (line.find("path=") == 0 && !webPathZone.empty())
                zoneWebPaths[webPathZone] = line.substr(5);
        }
        else if (inZone)
        {
            // Lire les champs de la zone
            if (line.find("name=") == 0)
            {
                currentZoneName = line.substr(5);
                currentZone.zoneName = currentZoneName;
            }
            else if (line.find("active=") == 0)
            {
                currentZone.isActive = (line.substr(7) == "true");
            }
        }
    }

    // Sauvegarder le dernier record et la dernière zone
    if (inRecord && inZone)
    {
        currentZone.records.push_back(currentRecord);
    }
    if (inZone && !currentZoneName.empty())
    {
        zones[currentZoneName] = currentZone;
    }

    inFile.close();
    std::cout << "Data loaded from " << filename << std::endl;
    return zones.size() > 0;
}
