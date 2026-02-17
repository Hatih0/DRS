#include "DRSServer.h"
#include <iostream>
#include <algorithm>

bool DRSServer::createZone(const std::string &zoneName)
{
    if (zones.find(zoneName) != zones.end())
    {
        return false;
    }
    DRSZone newZone;
    newZone.zoneName = zoneName;
    newZone.isActive = true;
    zones[zoneName] = newZone;
    std::cout << "Zone created: " << zoneName << std::endl;
    saveToFile("drs_data.json");
    return true;
}

bool DRSServer::deleteZone(const std::string &zoneName)
{
    auto it = zones.find(zoneName);
    if (it != zones.end())
    {
        zones.erase(it);
        std::cout << "Zone deleted: " << zoneName << std::endl;
        saveToFile("drs_data.json");
        return true;
    }
    return false;
}

std::vector<std::string> DRSServer::getZones() const
{
    std::vector<std::string> zoneList;
    for (const auto &zone : zones)
    {
        zoneList.push_back(zone.first);
    }
    return zoneList;
}

bool DRSServer::addRecord(const std::string &zoneName, const DRSRecord &record)
{
    auto it = zones.find(zoneName);
    if (it == zones.end())
        return false;
    it->second.records.push_back(record);
    std::cout << "Record added: " << record.name << " in zone " << zoneName << std::endl;
    saveToFile("drs_data.json");
    return true;
}

bool DRSServer::deleteRecord(const std::string &zoneName, const std::string &recordName)
{
    auto it = zones.find(zoneName);
    if (it == zones.end())
        return false;

    auto &records = it->second.records;
    auto recordIt = std::find_if(records.begin(), records.end(),
                                 [&recordName](const DRSRecord &r)
                                 { return r.name == recordName; });

    if (recordIt != records.end())
    {
        records.erase(recordIt);
        std::cout << "Record deleted: " << recordName << " from zone " << zoneName << std::endl;
        saveToFile("drs_data.json");
        return true;
    }
    return false;
}

std::vector<DRSRecord> DRSServer::getRecords(const std::string &zoneName) const
{
    auto it = zones.find(zoneName);
    if (it != zones.end())
    {
        return it->second.records;
    }
    return std::vector<DRSRecord>();
}

std::vector<DRSRecord> DRSServer::resolveRecord(const std::string &name, uint16_t type) const
{
    std::vector<DRSRecord> results;
    for (const auto &zone : zones)
    {
        for (const auto &record : zone.second.records)
        {
            if ((record.name == name || name.find("." + zone.first) != std::string::npos) &&
                (type == 255 || record.type == type))
            {
                results.push_back(record);
            }
        }
    }
    return results;
}

bool DRSServer::setWebPath(const std::string &zoneName, const std::string &webPath)
{
    if (zones.find(zoneName) == zones.end())
    {
        return false;
    }
    zoneWebPaths[zoneName] = webPath;
    std::cout << "Web path set for zone " << zoneName << ": " << webPath << std::endl;
    saveToFile("drs_data.json");
    return true;
}

std::string DRSServer::getWebPath(const std::string &zoneName) const
{
    auto it = zoneWebPaths.find(zoneName);
    if (it != zoneWebPaths.end())
    {
        return it->second;
    }
    return "";
}
