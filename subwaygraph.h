#ifndef SUBWAYGRAPH_H
#define SUBWAYGRAPH_H
#include "point.h"
#include "hash_functions.h"
#include "node.h"
#include <vector>
#include <unordered_map>
#include <utility>
#include <tuple>
#include <string>

class SubwayGraph {
public:
    SubwayGraph();
    void addNode(long long id, const Point& point, bool flag);
    void addEdge(long long id1, long long id2, double distance, int routeRef, std::string routeColour);
    void addnames(long long id, const Node& node, std::string name);
    std::vector<std::tuple<Point, std::string, std::string>> ShortestPath(long long start, long long end) const;
    std::vector<std::tuple<Point, std::string, std::string>> astarshortestpath(long long start, long long end) const;
    std::vector<std::tuple<Point, std::string, std::string>> dijkstra(long long start, long long end) const;
    std::unordered_map<long long, std::pair<Point,bool>> subwayNodes;//节点编号，节点坐标，是否为车站
    std::unordered_map<long long,std::pair<Node,std::string>> stations;//车站编号，车站坐标，车站名
    std::unordered_map<long long, std::vector<std::tuple<long long, double, int, std::string>>> subwayedges;//节点编号，节点编号，距离，线路号，颜色
};
#endif // SUBWAYGRAPH_H