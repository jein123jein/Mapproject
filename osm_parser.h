// #ifndef OSM_PARSER_H
// #define OSM_PARSER_H

// #include <vector>
// #include <unordered_map>
// #include "hash_functions.h"
// #include "vehicle.h"
// #include <string>
// #include <tuple>
// #include "node.h"

// class OSMParser {
// public:
//     OSMParser(const std::string& filename);
//     void parse();  // 解析 OSM 文件
//     std::unordered_map<long long, Node> getNodes() const;
//     std::vector<std::tuple<long long, long long, vehicle, std::string>> getWayNodes() const;
//     std::vector<long long> getStations() const;
//     std::vector<std::tuple<long long, long long, int, std::string>> getSubwayWays() const;
//     std::vector<std::tuple<long long, long long, int, std::string>> getBusWays() const;
//     std::unordered_map<long long, std::vector<long long>> getways() const;
//     std::unordered_map<long long,std::pair<Node,std::string>> getStationnames() const;
//     std::unordered_map<long long,std::pair<Node,std::string>> getBusStops() const;

// private:
//     std::string filename;
//     std::unordered_map<long long, Node> nodes;  // 节点 id -> 节点坐标
//     std::unordered_map<long long,std::pair<Node,std::string>> stations; // 地铁站编号，地铁站坐标，地铁站名
//     std::unordered_map<long long,std::pair<Node,std::string>> busStops; // 公交站编号，公交站坐标，公交站名
//     std::vector<long long> stationids;
//     std::vector<long long> busStopIds;
//     std::unordered_map<std::string, std::vector<long long>> nameToStations;
//     std::unordered_map<std::string, std::vector<long long>> nameToBusStops;
//     std::vector<std::tuple<long long, long long, vehicle, std::string>> wayNodes;  // 每条道路包含的节点对
//     std::unordered_map<long long, std::vector<long long>> ways; // way编号，way包含的nd节点编号
//     std::vector<std::tuple<long long, long long, int, std::string>> subwayWays; // 地铁线路
//     std::vector<std::tuple<long long, long long, int, std::string>> busWays; // 公交线路
// };

// #endif // OSM_PARSER_H

#ifndef OSM_PARSER_H
#define OSM_PARSER_H

#include <vector>
#include <unordered_map>
#include "hash_functions.h"
#include "vehicle.h"
#include <string>
#include <tuple>
#include "node.h"

class OSMParser {
public:
    OSMParser(const std::string& filename);
    void parse();  // 解析 OSM 文件
    std::unordered_map<long long, Node> getNodes() const;
    std::vector<std::tuple<long long, long long, vehicle, std::string, bool>> getWayNodes() const;
    std::vector<long long> getStations() const;
    std::vector<std::tuple<long long, long long, int, std::string>> getSubwayWays() const;
    std::vector<std::tuple<long long, long long, std::string, std::string>> getBusWays() const;
    std::unordered_map<long long, std::vector<long long>> getways() const;
    std::unordered_map<long long,std::pair<Node,std::string>> getStationnames() const;
    std::unordered_map<long long,std::pair<Node,std::string>> getBusStops() const;

private:
    std::string filename;
    std::unordered_map<long long, Node> nodes;  // 节点 id -> 节点坐标
    std::unordered_map<long long,std::pair<Node,std::string>> stations; // 地铁站编号，地铁站坐标，地铁站名
    std::unordered_map<long long,std::pair<Node,std::string>> busStops; // 公交站编号，公交站坐标，公交站名
    std::vector<long long> stationids;
    std::vector<long long> busStopIds;
    std::unordered_map<std::string, std::vector<long long>> nameToStations;
    std::unordered_map<std::string, std::vector<long long>> nameToBusStops;
    std::vector<std::tuple<long long, long long, vehicle, std::string, bool>> wayNodes;  // 每条道路包含的节点对
    std::unordered_map<long long, std::vector<long long>> ways; // way编号，way包含的nd节点编号
    std::vector<std::tuple<long long, long long, int, std::string>> subwayWays; // 地铁线路
    std::vector<std::tuple<long long, long long, std::string, std::string>> busWays; // 公交线路
};

#endif // OSM_PARSER_H