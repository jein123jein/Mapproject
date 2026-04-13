#include "subwaygraph.h"
#include "distance.h"
#include <cmath>
#include <queue>
#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <functional>
#include <boost/heap/fibonacci_heap.hpp>

SubwayGraph::SubwayGraph(){}

void SubwayGraph::addNode(long long id, const Point& point, bool flag) {
    if(subwayNodes.find(id)==subwayNodes.end())
    subwayNodes[id] = std::make_pair(point,flag);
}

void SubwayGraph::addEdge(long long id1, long long id2, double distance, int routeRef, std::string routeColour) {
    subwayedges[id1].push_back(std::make_tuple(id2, distance, routeRef, routeColour));
    subwayedges[id2].push_back(std::make_tuple(id1, distance, routeRef, routeColour));  // 因为道路是双向的
}

void SubwayGraph::addnames(long long id, const Node& node, std::string name) {
    stations[id] = std::make_pair(node,name);
}

// std::vector<std::pair<Point, std::string>> SubwayGraph::dijkstra(long long start, long long end) const {
//     // 优先队列用于存储待处理的节点，按距离排序
//     using NodeDist = std::pair<double, long long>;
//     std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;

//     // gScores 存储每个节点的最短距离
//     std::unordered_map<long long, double> gScore;
//     // previous 记录每个节点的前驱节点
//     std::unordered_map<long long, long long> previous;
//     // previousEdgeColor 记录每个节点的前驱边的颜色
//     std::unordered_map<long long, std::string> previousEdgeColor;
//     // visited 存储每个节点的访问状态
//     std::unordered_map<long long, bool> visited;

//     // 初始化所有节点的距离为正无穷，访问状态为未访问
//     for (const auto& node : subwayNodes) {
//         gScore[node.first] = std::numeric_limits<double>::infinity();
//         visited[node.first] = false;
//     }

//     // 起点的 gScore 初始化
//     gScore[start] = 0.0;
//     pq.push(std::make_pair(0.0, start));

//     // Dijkstra算法
//     while (!pq.empty()) {
//         auto [currentDist, currentNode] = pq.top();
//         pq.pop();

//         if (visited[currentNode]) continue;
//         visited[currentNode] = true;

//         // 如果到达终点，提前结束
//         if (currentNode == end) break;

//         // 遍历邻居
//         for (const auto& neighbor : subwayedges.at(currentNode)) {
//             long long neighborId = std::get<0>(neighbor);
//             double edgeWeight = std::get<1>(neighbor);
//             int routeRef = std::get<2>(neighbor);
//             std::string routeColour = std::get<3>(neighbor);

//             // 如果换乘，增加惩罚
//             if (previous.count(currentNode) && std::get<2>(subwayedges.at(previous[currentNode])[0]) != routeRef) {
//                 edgeWeight += 5.0; // 换乘惩罚
//             }

//             if (visited[neighborId]) continue;
//             double tentativeGScore = gScore[currentNode] + edgeWeight;

//             if (tentativeGScore < gScore[neighborId]) {
//                 gScore[neighborId] = tentativeGScore;
//                 previous[neighborId] = currentNode;
//                 previousEdgeColor[neighborId] = routeColour;
//                 pq.push(std::make_pair(tentativeGScore, neighborId));
//             }
//         }
//     }

//     // 如果无法找到路径，返回空
//     if (gScore[end] == std::numeric_limits<double>::infinity()) return {};

//     // 回溯路径
//     std::vector<std::pair<Point, std::string>> path;
//     for (long long at = end; at != start; at = previous[at]) {
//         path.push_back({subwayNodes.at(at).first, previousEdgeColor[at]});
//     }
//     path.push_back({subwayNodes.at(start).first, ""});
//     std::reverse(path.begin(), path.end());

//     return path;
// }
std::vector<std::tuple<Point, std::string, std::string>> SubwayGraph::dijkstra(long long start, long long end) const {
    // 优先队列用于存储待处理的节点，按距离排序
    using NodeDist = std::pair<double, long long>;
    std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;

    // gScores 存储每个节点的最短距离
    std::unordered_map<long long, double> gScore;
    // previous 记录每个节点的前驱节点
    std::unordered_map<long long, long long> previous;
    // previousEdgeColor 记录每个节点的前驱边的颜色
    std::unordered_map<long long, std::string> previousEdgeColor;
    // visited 存储每个节点的访问状态
    std::unordered_map<long long, bool> visited;

    // 初始化所有节点的距离为正无穷，访问状态为未访问
    for (const auto& node : subwayNodes) {
        gScore[node.first] = std::numeric_limits<double>::infinity();
        visited[node.first] = false;
    }

    // 起点的 gScore 初始化
    gScore[start] = 0.0;
    pq.push(std::make_pair(0.0, start));

    // Dijkstra算法
    while (!pq.empty()) {
        auto [currentDist, currentNode] = pq.top();
        pq.pop();

        if (visited[currentNode]) continue;
        visited[currentNode] = true;

        // 如果到达终点，提前结束
        if (currentNode == end) break;

        // 遍历邻居
        for (const auto& neighbor : subwayedges.at(currentNode)) {
            long long neighborId = std::get<0>(neighbor);
            double edgeWeight = std::get<1>(neighbor);
            int routeRef = std::get<2>(neighbor);
            std::string routeColour = std::get<3>(neighbor);

            // 如果换乘，增加惩罚
            if (previous.count(currentNode) && std::get<2>(subwayedges.at(previous[currentNode])[0]) != routeRef) {
                edgeWeight += 5.0; // 换乘惩罚
            }

            if (visited[neighborId]) continue;
            double tentativeGScore = gScore[currentNode] + edgeWeight;

            if (tentativeGScore < gScore[neighborId]) {
                gScore[neighborId] = tentativeGScore;
                previous[neighborId] = currentNode;
                previousEdgeColor[neighborId] = routeColour;
                pq.push(std::make_pair(tentativeGScore, neighborId));
            }
        }
    }

    // 如果无法找到路径，返回空
    if (gScore[end] == std::numeric_limits<double>::infinity()) return {};

    // 回溯路径
    std::vector<std::tuple<Point, std::string, std::string>> path;
    for (long long at = end; at != start; at = previous[at]) {
        std::string stationName = stations.count(at) ? stations.at(at).second : "";
        path.push_back({subwayNodes.at(at).first, previousEdgeColor[at], stationName});
    }
    std::string startStationName = stations.count(start) ? stations.at(start).second : "";
    path.push_back({subwayNodes.at(start).first, "", startStationName});
    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<std::tuple<Point, std::string, std::string>> SubwayGraph::astarshortestpath(long long start, long long end) const {
    // 启发式权重
    double alpha = 1.1;

    // 单向A*算法
    using NodeDist = std::pair<double, long long>;
    std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;

    std::unordered_map<long long, double> gScore;
    std::unordered_map<long long, long long> previous;
    std::unordered_map<long long, std::string> previousEdgeColor;
    std::unordered_map<long long, bool> visited;

    gScore[start] = 0.0;
    double startToEndHeuristic = alpha * haversine(subwayNodes.at(start).first.lat, subwayNodes.at(start).first.lon, 
                                                   subwayNodes.at(end).first.lat, subwayNodes.at(end).first.lon);
    pq.emplace(startToEndHeuristic, start);

    while (!pq.empty()) {
        auto [currentEstimatedCost, currentNode] = pq.top();
        pq.pop();

        if (visited[currentNode]) continue;
        visited[currentNode] = true;

        if (currentNode == end) {
            break;
        }
        
        // 检查当前节点是否在 edges 中
        auto it = subwayedges.find(currentNode);
        if (it == subwayedges.end()) continue;

        for (const auto& neighbor : it->second) {
            long long neighborId = std::get<0>(neighbor);
            double edgeWeight = std::get<1>(neighbor);
            std::string routeColour = std::get<3>(neighbor);

            if (visited[neighborId]) continue;

            double tentativeGScore = gScore[currentNode] + edgeWeight;

            auto [it, inserted] = gScore.emplace(neighborId, std::numeric_limits<double>::infinity());
            if (tentativeGScore < it->second) {
                it->second = tentativeGScore;
                previous[neighborId] = currentNode;
                previousEdgeColor[neighborId] = routeColour;

                double heuristic = alpha * haversine(subwayNodes.at(neighborId).first.lat, subwayNodes.at(neighborId).first.lon, 
                                                     subwayNodes.at(end).first.lat, subwayNodes.at(end).first.lon);
                double fScore = tentativeGScore + heuristic;

                pq.emplace(fScore, neighborId);
            }
        }
    }

    // 如果无法找到路径，返回空
    if (gScore[end] == std::numeric_limits<double>::infinity()) return {};

    // 回溯路径
    std::vector<std::tuple<Point, std::string, std::string>> path;
    for (long long at = end; at != start; at = previous[at]) {
        std::string stationName = stations.count(at) ? stations.at(at).second : "";
        path.push_back({subwayNodes.at(at).first, previousEdgeColor[at], stationName});
    }
    std::string startStationName = stations.count(start) ? stations.at(start).second : "";
    path.push_back({subwayNodes.at(start).first, "", startStationName});
    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<std::tuple<Point, std::string, std::string>> SubwayGraph::ShortestPath(long long start, long long end) const {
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

    double startToEndHeuristic = alpha * haversine(subwayNodes.at(start).first.lat, subwayNodes.at(start).first.lon,
                                                   subwayNodes.at(end).first.lat, subwayNodes.at(end).first.lon);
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

            auto it = subwayedges.find(forwardNode);
            if (it == subwayedges.end()) continue;

            // 遍历邻居
            for (const auto& neighbor : it->second) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                int routeRef = std::get<2>(neighbor);
                std::string routeColour = std::get<3>(neighbor);

                // 如果换乘，增加惩罚
                if (forwardPrevious.count(forwardNode) && std::get<2>(subwayedges.at(forwardPrevious[forwardNode])[0]) != routeRef) {
                    edgeWeight += 10.0; // 换乘惩罚
                }

                if (forwardVisited[neighborId]) continue;
                double tentativeGScore = forwardGScore[forwardNode] + edgeWeight;

                auto [it, inserted] = forwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    forwardPrevious[neighborId] = forwardNode;
                    forwardEdgeColor[neighborId] = routeColour;

                    // 使用启发式系数 alpha
                    double heuristic = alpha * haversine(subwayNodes.at(neighborId).first.lat, subwayNodes.at(neighborId).first.lon,
                                                         subwayNodes.at(end).first.lat, subwayNodes.at(end).first.lon);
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
            
            auto it = subwayedges.find(backwardNode);
            if (it == subwayedges.end()) continue;
            // 遍历邻居
            for (const auto& neighbor : it->second) {
                long long neighborId = std::get<0>(neighbor);
                double edgeWeight = std::get<1>(neighbor);
                int routeRef = std::get<2>(neighbor);
                std::string routeColour = std::get<3>(neighbor);

                // 如果换乘，增加惩罚
                if (backwardPrevious.count(backwardNode) && std::get<2>(subwayedges.at(backwardPrevious[backwardNode])[0]) != routeRef) {
                    edgeWeight += 10.0; // 换乘惩罚
                }

                if (backwardVisited[neighborId]) continue;
                double tentativeGScore = backwardGScore[backwardNode] + edgeWeight;

                auto [it, inserted] = backwardGScore.emplace(neighborId, std::numeric_limits<double>::infinity());
                if (tentativeGScore < it->second) {
                    it->second = tentativeGScore;
                    backwardPrevious[neighborId] = backwardNode;
                    backwardEdgeColor[neighborId] = routeColour;

                    double heuristic = alpha * haversine(subwayNodes.at(neighborId).first.lat, subwayNodes.at(neighborId).first.lon,
                                                         subwayNodes.at(start).first.lat, subwayNodes.at(start).first.lon);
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
        if (at == start || at == meetingNode || (forwardPrevious.count(at) && std::get<2>(subwayedges.at(forwardPrevious[at])[0]) != std::get<2>(subwayedges.at(at)[0]))) {
            stationName = stations.count(at) ? stations.at(at).second : "";
        }
        path.push_back({subwayNodes.at(at).first, forwardEdgeColor[at], stationName});
    }
    std::string startStationName = stations.count(start) ? stations.at(start).second : "";
    path.push_back({subwayNodes.at(start).first, "", startStationName});
    std::reverse(path.begin(), path.end());

    // 回溯反向路径
    for (long long at = backwardPrevious[meetingNode]; at != end; at = backwardPrevious[at]) {
        std::string stationName = "";
        if (at == end || at == meetingNode || (backwardPrevious.count(at) && std::get<2>(subwayedges.at(backwardPrevious[at])[0]) != std::get<2>(subwayedges.at(at)[0]))) {
            stationName = stations.count(at) ? stations.at(at).second : "";
        }
        path.push_back({subwayNodes.at(at).first, backwardEdgeColor[at], stationName});
    }
    std::string endStationName = stations.count(end) ? stations.at(end).second : "";
    path.push_back({subwayNodes.at(end).first, "", endStationName});

    return path;
}