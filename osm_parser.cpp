#include "osm_parser.h"
#include "pugixml.hpp"
#include <iostream>
#include <cmath>
#include <string>

OSMParser::OSMParser(const std::string& filename) : filename(filename) {}

void OSMParser::parse() {
    pugi::xml_document doc;
    if (!doc.load_file(filename.c_str())) {
        std::cerr << "Could not load file: " << filename << std::endl;
        return;
    }
    // Parse nodes
    for (pugi::xml_node node = doc.child("osm").child("node"); node; node = node.next_sibling("node")) {
        long long id = std::stoll(node.attribute("id").as_string());
        double lat = node.attribute("lat").as_double();
        double lon = node.attribute("lon").as_double();
        nodes[id] = {lat, lon};
        
        bool isStation = false;
        bool isBusStop = false;
        std::string name;

        for (pugi::xml_node tag = node.child("tag"); tag; tag = tag.next_sibling("tag")) {
            std::string key = tag.attribute("k").as_string();
            std::string value = tag.attribute("v").as_string();

            if (key == "subway" && value == "yes") {
                isStation = true;
            }
            
            if (key == "bus" && value == "yes") {
                isBusStop = true;
            }

            if (key == "name") {
                name = value;
            }
        }
    
        if (isStation) {
            stations[id] = std::make_pair(Node{lat, lon}, name);
            stationids.push_back(id);
            nameToStations[name].push_back(id);
        }

        if (isBusStop) {
            busStops[id] = std::make_pair(Node{lat, lon}, name);
            busStopIds.push_back(id);
            nameToBusStops[name].push_back(id);
        }
    }

    // 添加具有相同 name 的地铁站节点之间的边
    for (const auto& entry : nameToStations) {
        const std::vector<long long>& stationList = entry.second;
        for (size_t i = 0; i < stationList.size(); ++i) {
            for (size_t j = i + 1; j < stationList.size(); ++j) {
                long long id1 = stationList[i];
                long long id2 = stationList[j];
                subwayWays.push_back(std::make_tuple(id1, id2, 0, "#FF0000"));
            }
        }
    }

    for (pugi::xml_node way = doc.child("osm").child("way"); way; way = way.next_sibling("way")) {
        bool isHighway = false;
        vehicle veh = {true, true, true, false, false, false}; // 默认值
        bool isSubway = false;
        bool oneway = false;
        int speed=0;
        std::string highwayName;

        // Check if the way is tagged as a highway
        for (pugi::xml_node tag = way.child("tag"); tag; tag = tag.next_sibling("tag")) {
            std::string key = tag.attribute("k").as_string();
            std::string value = tag.attribute("v").as_string();

            if (key == "highway") {
                isHighway = true;

                if (value == "motorway" || value == "motorway_link" || value == "trunk" || value == "trunk_link"
                    || value == "motorway_junction") {
                    veh.bike = false;
                    veh.foot = false;
                }

                if (value == "motorway" || value == "trunk" || value == "motorway_link" || value == "trunk_link" 
                    || value == "motorway_junction") {
                    veh.motorway = true;
                }
            }

            if (key == "oneway" && value == "yes") {
                oneway = true;
            }

            if (key == "bicycle" && value == "no") {
                veh.bike = false;
            }

            if (key == "foot" && value == "no") {
                veh.foot = false;
            }

            if (key == "access" && value == "no"){
                veh.car = false;
                veh.bike = false;
                veh.foot = false;
            }

            if (key == "bicycle" && value == "yes") {
                veh.bike = true;
            }

            if (key == "foot" && value == "yes") {
                veh.foot = true;
            }

            if (key == "motorcar" && value == "yes") {
                veh.motorway = true;
            }

            if (key == "name") {
                highwayName = value;
            }

            if (key == "name" && (value.find("高速") != std::string::npos||value.find("高架") != std::string::npos||
                value.find("内环") != std::string::npos||value.find("外环") != std::string::npos||value.find("隧道") != std::string::npos)) {
                veh.highspeed = true;
            }

            if(key == "maxspeed"){
                speed = std::stoi(value);
                if(speed>=80) veh.highspeed = true;
                if(speed>=60) veh.middlespeed = true;
            }

            if (key == "railway" && value == "subway") {
                isSubway = true;
            }
        }

        if (!isHighway && !isSubway) {
            continue; // Skip this way if it is not a highway or subway
        }

        std::vector<long long> wayNodeIds;
        for (pugi::xml_node nd = way.child("nd"); nd; nd = nd.next_sibling("nd")) {
            long long ref = std::stoll(nd.attribute("ref").as_string());
            wayNodeIds.push_back(ref);
        }
        ways[way.attribute("id").as_llong()] = wayNodeIds;

        if (isHighway) {
            std::vector<long long> wayNodeids;
            for (pugi::xml_node nd = way.child("nd"); nd; nd = nd.next_sibling("nd")) {
                long long ref = std::stoll(nd.attribute("ref").as_string());
                wayNodeids.push_back(ref);
            }

            for (size_t i = 0; i < wayNodeids.size() - 1; ++i) {
                wayNodes.push_back({wayNodeids[i], wayNodeids[i + 1], veh, highwayName, oneway});
            }
        }
    }

    // 解析关系
    for (pugi::xml_node relation = doc.child("osm").child("relation"); relation; relation = relation.next_sibling("relation")) {
        bool isSubwayRoute = false;
        bool isBusRoute = false;
        bool isStopArea = false;
        int routeRef = 0;
        std::string Ref;
        std::string routeColour;

        for (pugi::xml_node tag = relation.child("tag"); tag; tag = tag.next_sibling("tag")) {
            std::string key = tag.attribute("k").as_string();
            std::string value = tag.attribute("v").as_string();

            if (key == "route" && value == "subway") {
                isSubwayRoute = true;
            }

            if (key == "route" && value == "bus") {
                isBusRoute = true;
                routeColour = "blue";
            }

            if (key == "public_transport" && value == "stop_area") {
                isStopArea = true;
            }

        }

        for (pugi::xml_node tag = relation.child("tag"); tag; tag = tag.next_sibling("tag")) {
            std::string key = tag.attribute("k").as_string();
            std::string value = tag.attribute("v").as_string();

            if (isSubwayRoute && key == "ref") {
                routeRef = std::stoi(value);
            }
            
            if (isBusRoute && key == "ref") {
                Ref = value;
            }

            if (isSubwayRoute && key == "colour") {
                routeColour = value;
            }
        }

        if (isSubwayRoute) {
            for (pugi::xml_node member = relation.child("member"); member; member = member.next_sibling("member")) {
                std::string type = member.attribute("type").as_string();
                long long ref = std::stoll(member.attribute("ref").as_string());

                if (type == "way" && ways.count(ref)) {
                    const std::vector<long long>& wayNodeIds = ways[ref];
                    for (size_t i = 0; i < wayNodeIds.size() - 1; ++i) {
                        subwayWays.push_back(std::make_tuple(wayNodeIds[i], wayNodeIds[i + 1], routeRef, routeColour));
                    }
                }
            }
        }
        
        if(isBusRoute){
            for (pugi::xml_node member = relation.child("member"); member; member = member.next_sibling("member")) {
                std::string type = member.attribute("type").as_string();
                long long ref = std::stoll(member.attribute("ref").as_string());

                if (type == "way" && ways.count(ref)) {
                    const std::vector<long long>& wayNodeIds = ways[ref];
                    for (size_t i = 0; i < wayNodeIds.size() - 1; ++i) {
                        busWays.push_back(std::make_tuple(wayNodeIds[i], wayNodeIds[i + 1], Ref, routeColour));
                    }
                }
            }
        }

        if(isStopArea){
            std::vector<long long> members;
            for (pugi::xml_node member = relation.child("member"); member; member = member.next_sibling("member")) {
                if (std::string(member.attribute("type").as_string()) == "node") {
                    long long ref = member.attribute("ref").as_llong();
                    members.push_back(ref);
                }
            }
            for (size_t i = 0; i < members.size(); ++i) {
                for (size_t j = i + 1; j < members.size(); ++j) {
                    busWays.push_back(std::make_tuple(members[i], members[j], "0", "red"));
                }
            }
        }
    }
}

std::unordered_map<long long, Node> OSMParser::getNodes() const {
    return nodes;
}

std::vector<std::tuple<long long, long long, vehicle, std::string, bool>> OSMParser::getWayNodes() const {
    return wayNodes;
}

std::vector<long long> OSMParser::getStations() const {
    return stationids;
}

std::vector<std::tuple<long long, long long, int, std::string>> OSMParser::getSubwayWays() const {
    return subwayWays;
}

std::vector<std::tuple<long long, long long, std::string, std::string>> OSMParser::getBusWays() const {
    return busWays;
}

std::unordered_map<long long, std::vector<long long>> OSMParser::getways() const {
    return ways;
}

std::unordered_map<long long,std::pair<Node,std::string>> OSMParser::getStationnames() const {
    return stations;
}

std::unordered_map<long long,std::pair<Node,std::string>> OSMParser::getBusStops() const {
    return busStops;
}
