#include "busgraph.h"
#include "distance.h"
#include <queue>
#include <limits>
#include <algorithm>
#include <boost/heap/fibonacci_heap.hpp>

BusGraph::BusGraph() {}

void BusGraph::addNode(long long id, const Point& point, bool flag) {
    busNodes[id] = std::make_pair(point, flag);
}

void BusGraph::addEdge(long long id1, long long id2, double distance, std::string routeRef, std::string routeColour) {
    busEdges[id1].emplace_back(id2, distance, routeRef, routeColour);
    busEdges[id2].emplace_back(id1, distance, routeRef, routeColour); // 无向图
}

void BusGraph::addnames(long long id, const Node& node, std::string name) {
    busStops[id] = std::make_pair(node, name);
}

std::vector<std::tuple<Point, std::string, std::string>> BusGraph::ShortestPath(long long start, long long end) const {
    // 启发式权重
    double alpha = 1.1;

    // 斐波那契堆分别用于正向和反向搜索，按估计代价排序
    using NodeDist = std::pair<double, long long>;
    using FibHeap = boost::heap::fibonacci_heap<NodeDist, boost::heap::compare<std::greater<NodeDist>>>;
    FibHeap forwardPQ, backwardPQ;

    // gScores 存储正向和反向搜索的实际最短距离
    std::unordered_map<long long, double> forwardGScore, backwardGScore;
    // previous 记录正向和反向搜索的前驱节点
    std::unordered_map<long long, long long> forwardPrevious, backwardPrevious;
    // previousEdgeColor 记录每个节点的前驱边的颜色
    std::unordered_map<long long, std::string> forwardEdgeColor, backwardEdgeColor;
    // visited 存储正向和反向搜索的访问状态
    std::unordered_map<long long, bool> forwardVisited, backwardVisited;

    // 起点和终点的 gScore 初始化
    forwardGScore[start] = 0.0;
    backwardGScore[end] = 0.0;

    double startToEndHeuristic = alpha * haversine(busNodes.at(start).first.lat, busNodes.at(start).first.lon,
                                                   busNodes.at(end).first.lat, busNodes.at(end).first.lon);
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

            // 遍历邻居
            for (const auto& neighbor : busEdges.at(forwardNode)) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                std::string routeRef = std::get<2>(neighbor);
                std::string routeColour = std::get<3>(neighbor);

                // 如果换乘，增加惩罚
                if (forwardPrevious.count(forwardNode) && std::get<2>(busEdges.at(forwardPrevious[forwardNode])[0]) != routeRef) {
                    edgeWeight += 5.0; // 换乘惩罚
                }

                if (forwardVisited[neighborId]) continue;
                double tentativeGScore = forwardGScore[forwardNode] + edgeWeight;

                auto [it, inserted] = forwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    forwardPrevious[neighborId] = forwardNode;
                    forwardEdgeColor[neighborId] = routeColour;

                    // 使用启发式系数 alpha
                    double heuristic = alpha * haversine(busNodes.at(neighborId).first.lat, busNodes.at(neighborId).first.lon,
                                                         busNodes.at(end).first.lat, busNodes.at(end).first.lon);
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

            // 遍历邻居
            for (const auto& neighbor : busEdges.at(backwardNode)) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                std::string routeRef = std::get<2>(neighbor);
                std::string routeColour = std::get<3>(neighbor);

                // 如果换乘，增加惩罚
                if (backwardPrevious.count(backwardNode) && std::get<2>(busEdges.at(backwardPrevious[backwardNode])[0]) != routeRef) {
                    edgeWeight += 5.0; // 换乘惩罚
                }

                if (backwardVisited[neighborId]) continue;
                double tentativeGScore = backwardGScore[backwardNode] + edgeWeight;

                auto [it, inserted] = backwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    backwardPrevious[neighborId] = backwardNode;
                    backwardEdgeColor[neighborId] = routeColour;

                    double heuristic = alpha * haversine(busNodes.at(neighborId).first.lat, busNodes.at(neighborId).first.lon,
                                                         busNodes.at(start).first.lat, busNodes.at(start).first.lon);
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
        std::string stationName = "";
        if (at == start || at == meetingNode || (forwardPrevious.count(at) && std::get<2>(busEdges.at(forwardPrevious[at])[0]) != std::get<2>(busEdges.at(at)[0]))) {
            stationName = busStops.count(at) ? busStops.at(at).second : "";
        }
        path.push_back({busNodes.at(at).first, forwardEdgeColor[at], stationName});
    }
    std::string startStationName = busStops.count(start) ? busStops.at(start).second : "";
    path.push_back({busNodes.at(start).first, "", startStationName});
    std::reverse(path.begin(), path.end());

    // 回溯反向路径
    for (long long at = backwardPrevious[meetingNode]; at != end; at = backwardPrevious[at]) {
        std::string stationName = "";
        if (at == end || at == meetingNode || (backwardPrevious.count(at) && std::get<2>(busEdges.at(backwardPrevious[at])[0]) != std::get<2>(busEdges.at(at)[0]))) {
            stationName = busStops.count(at) ? busStops.at(at).second : "";
        }
        path.push_back({busNodes.at(at).first, backwardEdgeColor[at], stationName});
    }
    std::string endStationName = busStops.count(end) ? busStops.at(end).second : "";
    path.push_back({busNodes.at(end).first, "", endStationName});

    return path;
}

std::vector<std::pair<Point, std::string>> BusGraph::dijkstra(long long start, long long end) const {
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

        for (const auto& neighbor : busEdges.at(currentNode)) {
            long long neighborId = std::get<0>(neighbor);
            double edgeWeight = std::get<1>(neighbor);
            std::string edgeName = std::get<3>(neighbor);

            if (visited[neighborId]) continue;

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

    std::vector<std::pair<Point, std::string>> path;
    for (long long at = end; at != start; at = previous[at]) {
        path.push_back({busNodes.at(at).first, previousEdgeName[at]});
    }
    path.push_back({busNodes.at(start).first, ""});
    std::reverse(path.begin(), path.end());

    return path;
}