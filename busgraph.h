#ifndef BUSGRAPH_H
#define BUSGRAPH_H
#include "point.h"
#include "hash_functions.h"
#include "node.h"
#include <vector>
#include <unordered_map>
#include <utility>
#include <tuple>
#include <string>

class BusGraph {
public:
    BusGraph();
    void addNode(long long id, const Point& point, bool flag);
    void addEdge(long long id1, long long id2, double distance, std::string routeRef, std::string routeColour);
    void addnames(long long id, const Node& node, std::string name);
    std::vector<std::tuple<Point, std::string, std::string>> ShortestPath(long long start, long long end) const;
    std::vector<std::pair<Point, std::string>> dijkstra(long long start, long long end) const;
    std::unordered_map<long long, std::pair<Point,bool>> busNodes; // 节点编号，节点坐标，是否为车站
    std::unordered_map<long long,std::pair<Node,std::string>> busStops; // 车站编号，车站坐标，车站名
    std::unordered_map<long long, std::vector<std::tuple<long long, double, std::string, std::string>>> busEdges; // 节点编号，节点编号，距离，线路号，颜色
};
#endif // BUSGRAPH_H