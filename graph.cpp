#include "graph.h"
#include "distance.h"
#include <cmath>
#include <queue>
#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <functional>
#include <boost/heap/fibonacci_heap.hpp>

Graph::Graph(){}

void Graph::addNode(long long id, const Point& point) {
    if(nodes.find(id)==nodes.end())
    nodes[id] = point;
}

void Graph::addEdge(long long id1, long long id2, double distance, const vehicle& veh, std::string name, bool oneway) {
    if(oneway == false){
        edges[id1].push_back(std::make_tuple(id2, distance, veh, name));
        edges[id2].push_back(std::make_tuple(id1, distance, veh, name));  // 因为道路是双向的
    }
    else edges[id1].push_back(std::make_tuple(id2, distance, veh, name));
}
bool Graph::isPointInPolygon(const Point& point, const std::vector<Point>& polygon) const {
    int n = polygon.size();
    bool inside = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        if (((polygon[i].lon > point.lon) != (polygon[j].lon > point.lon)) &&
            (point.lat < (polygon[j].lat - polygon[i].lat) * (point.lon - polygon[i].lon) / (polygon[j].lon - polygon[i].lon) + polygon[i].lat)) {
            inside = !inside;
        }
    }
    return inside;
}

std::vector<std::tuple<Point, std::string, std::string>> Graph::dijkstra(long long start, long long end, int mode, const std::vector<std::vector<Point>>& polygons) const {
    using NodeDist = std::pair<double, long long>;
    std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;

    std::unordered_map<long long, double> gScore;
    std::unordered_map<long long, long long> previous;
    std::unordered_map<long long, std::string> previousEdgeName;
    std::unordered_map<long long, bool> visited;

    gScore[start] = 0.0;
    pq.push(std::make_pair(0.0, start));

    while (!pq.empty()) {
        auto [currentDist, currentNode] = pq.top();
        pq.pop();

        if (visited[currentNode]) continue;
        visited[currentNode] = true;

        if (currentNode == end) break;

        // 检查当前节点是否在 edges 中
        auto it = edges.find(currentNode);
        if (it == edges.end()) continue;

        for (const auto& neighbor : it->second) {
            long long neighborId = std::get<0>(neighbor);
            double edgeWeight = std::get<1>(neighbor);
            const vehicle& veh = std::get<2>(neighbor);
            std::string edgeName = std::get<3>(neighbor);

            if ((mode == 1 && !veh.bike) || (mode == 2 && !veh.foot) || (mode == 3 && !veh.car)) {
                continue;
            }
            if (mode == 3 && veh.motorway == true) {
                if (veh.highspeed == true) edgeWeight = edgeWeight * 0.6;
                else if(veh.middlespeed == true) edgeWeight = edgeWeight * 0.7;
                else edgeWeight = edgeWeight * 0.8;
            }
            if (visited[neighborId]) continue;

            bool inPolygon = false;
            for (const auto& polygon : polygons) {
                if (isPointInPolygon(nodes.at(neighborId), polygon)) {
                    inPolygon = true;
                    break;
                }
            }
            if (inPolygon) continue;

            double tentativeGScore = gScore[currentNode] + edgeWeight;

            auto [it, inserted] = gScore.emplace(neighborId, std::numeric_limits<double>::infinity());
            if (tentativeGScore < it->second) {
                it->second = tentativeGScore;
                previous[neighborId] = currentNode;
                previousEdgeName[neighborId] = edgeName;
                pq.push(std::make_pair(tentativeGScore, neighborId));
            }
        }
    }

    if (visited[end] == false) return {};

    std::vector<std::tuple<Point, std::string, std::string>> path;
    for (long long at = end; at != start; at = previous[at]) {
        path.push_back({nodes.at(at), "#008000", previousEdgeName[at]});
    }
    path.push_back({nodes.at(start), "#008000", ""});
    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<std::tuple<Point, std::string, std::string>> Graph::astargetshortest(long long start, long long end, int mode, const std::vector<std::vector<Point>>& polygons) const {
    // 启发式权重
    double alpha;
    if (mode == 3) alpha = 1.1;
    else alpha = 1.3;

    using NodeDist = std::pair<double, long long>;
    std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;

    std::unordered_map<long long, double> gScores;
    std::unordered_map<long long, long long> previous;
    std::unordered_map<long long, std::string> previousEdgeName;
    std::unordered_map<long long, int> visited;

    gScores[start] = 0;
    double startToEndHeuristic = alpha * haversine(nodes.at(start).lat, nodes.at(start).lon, 
                                                   nodes.at(end).lat, nodes.at(end).lon);
    pq.emplace(startToEndHeuristic, start);

    while (!pq.empty()) {
        auto [currentEstimatedCost, currentNode] = pq.top();
        pq.pop();

        if (visited[currentNode]) continue;
        visited[currentNode] = 1;

        if (currentNode == end) {
            break;
        }
        
        // 检查当前节点是否在 edges 中
        auto it = edges.find(currentNode);
        if (it == edges.end()) continue;

        for (const auto& neighbor : it->second) {
            long long neighborId = std::get<0>(neighbor);
            double edgeWeight = std::get<1>(neighbor);
            const vehicle& veh = std::get<2>(neighbor);
            std::string edgeName = std::get<3>(neighbor);

            if ((mode == 1 && !veh.bike) || (mode == 2 && !veh.foot) || (mode == 3 && !veh.car)) {
                continue;
            }
            if (mode == 3 && veh.motorway == true) {
                if (veh.highspeed == true) edgeWeight = edgeWeight * 0.6;
                else if(veh.middlespeed == true) edgeWeight = edgeWeight * 0.7;
                else edgeWeight = edgeWeight * 0.8;
            }
            if (visited[neighborId]) continue;

            // 检查邻居节点是否在 nodes 中
            auto nodeIt = nodes.find(neighborId);
            if (nodeIt == nodes.end()) continue;

            bool inPolygon = false;
            for (const auto& polygon : polygons) {
                if (isPointInPolygon(nodeIt->second, polygon)) {
                    inPolygon = true;
                    break;
                }
            }
            if (inPolygon) continue;

            double tentativeGScore = gScores[currentNode] + edgeWeight;

            auto [it, inserted] = gScores.emplace(neighborId, std::numeric_limits<double>::infinity());
            if (tentativeGScore < it->second) {
                it->second = tentativeGScore;
                previous[neighborId] = currentNode;
                previousEdgeName[neighborId] = edgeName;

                double heuristic = alpha * haversine(nodes.at(neighborId).lat, nodes.at(neighborId).lon, 
                                                     nodes.at(end).lat, nodes.at(end).lon);
                double fScore = tentativeGScore + heuristic;

                pq.emplace(fScore, neighborId);
            }

        }
    }

    if (visited[end] == 0) return {};

    std::vector<std::tuple<Point, std::string, std::string>> path;
    for (long long at = end; at != start; at = previous[at]) {
        path.push_back({nodes.at(at), "#008000", previousEdgeName[at]});
    }
    path.push_back({nodes.at(start), "#008000", ""});
    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<std::tuple<Point, std::string, std::string>> Graph::ShortestPath(long long start, long long end, int mode, const std::vector<std::vector<Point>>& polygons) const {
    // 启发式权重
    double alpha;
    if (mode == 3) alpha = 1.2;
    else alpha = 1.4;

    // 斐波那契堆分别用于正向和反向搜索，按估计代价排序
    using NodeDist = std::pair<double, long long>;
    using FibHeap = boost::heap::fibonacci_heap<NodeDist, boost::heap::compare<std::greater<NodeDist>>>;
    FibHeap forwardPQ, backwardPQ;

    // gScores 存储正向和反向搜索的实际最短距离
    std::unordered_map<long long, double> forwardGScore, backwardGScore;
    // previous 记录正向和反向搜索的前驱节点
    std::unordered_map<long long, long long> forwardPrevious, backwardPrevious;
    // previousEdgeName 记录每个节点的前驱边的名称
    std::unordered_map<long long, std::string> forwardEdgeName, backwardEdgeName;
    // visited 存储正向和反向搜索的访问状态
    std::unordered_map<long long, bool> forwardVisited, backwardVisited;

    // 起点和终点的 gScore 初始化
    forwardGScore[start] = 0.0;
    backwardGScore[end] = 0.0;

    double startToEndHeuristic = alpha * haversine(nodes.at(start).lat, nodes.at(start).lon,
                                                   nodes.at(end).lat, nodes.at(end).lon);
    forwardPQ.push(std::make_pair(startToEndHeuristic, start));
    backwardPQ.push(std::make_pair(startToEndHeuristic, end));

    double bestCost = std::numeric_limits<double>::infinity();
    long long meetingNode = -1;

    // 双向搜索
    while (!forwardPQ.empty() && !backwardPQ.empty()) {
        // 正向扩展
        if (!forwardPQ.empty()) {
            auto forwardTop = forwardPQ.top();
            forwardPQ.pop();
            auto [forwardFScore, forwardNode] = forwardTop;

            if (forwardVisited[forwardNode]) continue;
            forwardVisited[forwardNode] = true;

            // 检查当前节点是否在 edges 中
            auto it = edges.find(forwardNode);
            if (it == edges.end()) continue;

            // 遍历邻居
            for (const auto& neighbor : it->second) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                const vehicle& veh = std::get<2>(neighbor);
                std::string edgeName = std::get<3>(neighbor);

                // 根据 mode 过滤邻居
                if ((mode == 1 && !veh.bike) || (mode == 2 && !veh.foot) || (mode == 3 && !veh.car)) {
                    continue;
                }
                if (mode == 3 && veh.motorway == true) {
                    if (veh.highspeed == true) edgeWeight = edgeWeight * 0.6;
                    else if(veh.middlespeed == true) edgeWeight = edgeWeight * 0.7;
                    else edgeWeight = edgeWeight * 0.8;
                }
                if (forwardVisited[neighborId]) continue;
                double tentativeGScore = forwardGScore[forwardNode] + edgeWeight;

                // 检查邻居是否在多边形内
                bool inPolygon = false;
                for (const auto& polygon : polygons) {
                    if (isPointInPolygon(nodes.at(neighborId), polygon)) {
                        inPolygon = true;
                        break;
                    }
                }
                if (inPolygon) continue;

                auto [it, inserted] = forwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    forwardPrevious[neighborId] = forwardNode;
                    forwardEdgeName[neighborId] = edgeName;

                    // 使用启发式系数 alpha
                    double heuristic = alpha * haversine(nodes.at(neighborId).lat, nodes.at(neighborId).lon,
                                                         nodes.at(end).lat, nodes.at(end).lon);
                    forwardPQ.push(std::make_pair(tentativeGScore + heuristic, neighborId));
                }

                // 更新最优路径
                if (backwardVisited[neighborId]) {
                    double totalCost = tentativeGScore + backwardGScore[neighborId];
                    if (totalCost < bestCost) {
                        bestCost = totalCost;
                        meetingNode = neighborId;
                    }
                }
            }
        }

        // 反向扩展
        if (!backwardPQ.empty()) {
            auto backwardTop = backwardPQ.top();
            backwardPQ.pop();
            auto [backwardFScore, backwardNode] = backwardTop;

            if (backwardVisited[backwardNode]) continue;
            backwardVisited[backwardNode] = true;
            
            // 检查当前节点是否在 edges 中
            auto it = edges.find(backwardNode);
            if (it == edges.end()) continue;
            // 遍历邻居
            for (const auto& neighbor : it->second) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                const vehicle& veh = std::get<2>(neighbor);
                std::string edgeName = std::get<3>(neighbor);

                // 根据 mode 过滤邻居
                if ((mode == 1 && !veh.bike) || (mode == 2 && !veh.foot) || (mode == 3 && !veh.car)) {
                    continue;
                }

                if (mode == 3 && veh.motorway == true) {
                    if (veh.highspeed == true) edgeWeight = edgeWeight * 0.6;
                    else if(veh.middlespeed == true) edgeWeight = edgeWeight * 0.7;
                    else edgeWeight = edgeWeight * 0.8;
                }

                if (backwardVisited[neighborId]) continue;
                double tentativeGScore = backwardGScore[backwardNode] + edgeWeight;

                // 检查邻居是否在多边形内
                bool inPolygon = false;
                for (const auto& polygon : polygons) {
                    if (isPointInPolygon(nodes.at(neighborId), polygon)) {
                        inPolygon = true;
                        break;
                    }
                }
                if (inPolygon) continue;

                auto [it, inserted] = backwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    backwardPrevious[neighborId] = backwardNode;
                    backwardEdgeName[neighborId] = edgeName;

                    double heuristic = alpha * haversine(nodes.at(neighborId).lat, nodes.at(neighborId).lon,
                                                         nodes.at(start).lat, nodes.at(start).lon);
                    backwardPQ.push(std::make_pair(tentativeGScore + heuristic, neighborId));
                }

                // 更新最优路径
                if (forwardVisited[neighborId]) {
                    double totalCost = tentativeGScore + forwardGScore[neighborId];
                    if (totalCost < bestCost) {
                        bestCost = totalCost;
                        meetingNode = neighborId;
                    }
                }
            }
        }

        // 终止条件
        if (!forwardPQ.empty() && !backwardPQ.empty() &&
            forwardPQ.top().first + backwardPQ.top().first >= bestCost) {
            break;
        }
    }

    // 如果无法找到路径，返回空
    if (meetingNode == -1) return {};

    // 回溯正向路径
    std::vector<std::tuple<Point, std::string, std::string>> path;
    for (long long at = meetingNode; at != start; at = forwardPrevious[at]) {
        path.push_back({nodes.at(at), "#008000", forwardEdgeName[at]});
    }
    path.push_back({nodes.at(start), "#008000", ""});
    std::reverse(path.begin(), path.end());

    // 回溯反向路径
    for (long long at = backwardPrevious[meetingNode]; at != end; at = backwardPrevious[at]) {
        path.push_back({nodes.at(at), "#008000", backwardEdgeName[at]});
    }
    path.push_back({nodes.at(end), "#008000", ""});

    return path;
}