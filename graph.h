#ifndef GRAPH_H
#define GRAPH_H

#include "point.h"
#include "vehicle.h"
#include "hash_functions.h"
#include <vector>
#include <unordered_map>
#include <utility>
#include <tuple>
#include <string>

class Graph {
public:
    Graph();
    void addNode(long long id, const Point& point);
    void addEdge(long long id1, long long id2, double distance, const vehicle& veh, std::string name, bool oneway);
    //void addEdge(long long id1, long long id2, double distance, const vehicle& veh);
    std::vector<long long> getNeighbors(long long nodeId) const;
    // double getHeuristic(long long nodeId, long long end) ;
    std::vector<Point> getShortestPath(long long start, long long end) const;
     bool isPointInPolygon(const Point& point, const std::vector<Point>& polygon) const;
    //std::vector<Point> getShortestPath2(long long start, long long end) const;
    std::vector<std::tuple<Point,std::string,std::string>> astargetshortest(long long start, long long end, int mode,  const std::vector<std::vector<Point>>& polygons) const;
    //std::vector<Point> astargetshortest2(long long start, long long end) const;
    std::vector<std::tuple<Point,std::string,std::string>> dijkstra(long long start, long long end, int mode,  const std::vector<std::vector<Point>>& polygons) const;
    std::vector<std::tuple<Point,std::string,std::string>> ShortestPath(long long start, long long end, int mode, const std::vector<std::vector<Point>>& polygons) const;
    //std::vector<Point> ShortestPathforwalking(long long start, long long end, int mode) const;
    std::unordered_map<long long, Point> nodes;
    std::unordered_map<long long, std::vector<std::tuple<long long, double, vehicle, std::string>>> edges;
};

#endif // GRAPH_H
