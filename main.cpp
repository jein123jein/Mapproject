#include "crow.h"
#include "graph.h"
#include "subwaygraph.h"
#include "busgraph.h"
#include "osm_parser.h"
#include "quadtree.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <limits>
#include <string>
#include <algorithm>
#include <nlohmann/json.hpp>

using json = nlohmann::json;


int main() {
        // 假设经纬度范围和四叉树容量
    double minLat = 30, maxLat = 32, minLon = 120, maxLon = 123;

    OSMParser parser("shanghai.osm");
    parser.parse();
    Graph graph;
    SubwayGraph subwaygraph;
    BusGraph busgraph;
    // 创建四叉树并插入节点
    QuadtreeNode quadTree(minLat, maxLat, minLon, maxLon);
    QuadtreeNode quadTree2(minLat, maxLat, minLon, maxLon);
    QuadtreeNode quadTree3(minLat, maxLat, minLon, maxLon);

    auto ways = parser.getWayNodes();
    auto nodes = parser.getNodes();  // 获取节点信息
    auto stations = parser.getStations();  // 获取车站信息
    auto busStops = parser.getBusStops();  // 获取公交站信息
    auto nameToStations = parser.getStationnames();  // 获取车站名
    auto subwayways = parser.getSubwayWays();  // 获取地铁信息
    auto busways = parser.getBusWays();  // 获取公交信息

    for(const auto& name: nameToStations){
        subwaygraph.addnames(name.first,name.second.first,name.second.second);
    }

    // Add edges to graph
    for (const auto& way : ways) {
        long long id1 = std::get<0>(way);
        long long id2 = std::get<1>(way);
        vehicle veh = std::get<2>(way);
        std::string name = std::get<3>(way);
        bool oneway = std::get<4>(way);
        double distance = haversine(nodes[id1].lat, nodes[id1].lon, nodes[id2].lat, nodes[id2].lon);
        graph.addNode(id1, Point(nodes[id1].lat, nodes[id1].lon));
        graph.addNode(id2, Point(nodes[id2].lat, nodes[id2].lon));
        graph.addEdge(id1, id2, distance, veh, name, oneway);
    }

    // Add subway edges to graph
    for (const auto& subwayway : subwayways) {
        long long id1 = std::get<0>(subwayway);
        long long id2 = std::get<1>(subwayway);
        int routeRef = std::get<2>(subwayway);
        std::string routeColour = std::get<3>(subwayway);
        double distance = haversine(nodes[id1].lat, nodes[id1].lon, nodes[id2].lat, nodes[id2].lon);
        if(std::find(stations.begin(),stations.end(),id1)!=stations.end())subwaygraph.addNode(id1, Point(nodes[id1].lat, nodes[id1].lon),true);
        else subwaygraph.addNode(id1, Point(nodes[id1].lat, nodes[id1].lon),false);
        if(std::find(stations.begin(),stations.end(),id2)!=stations.end())subwaygraph.addNode(id2, Point(nodes[id2].lat, nodes[id2].lon),true);
        else subwaygraph.addNode(id2, Point(nodes[id2].lat, nodes[id2].lon),false);
        subwaygraph.addEdge(id1, id2, distance, routeRef, routeColour);
    }

    // 插入所有节点到四叉树
    for (const auto& way : ways) {
        auto it = nodes.find(std::get<0>(way));  // 查找节点        
        if (it != nodes.end()) {  // 如果找到了节点
            Node node = nodes[std::get<0>(way)];  // 获取对应的节点数据
            quadTree.insert(std::get<0>(way), node); 
        }
    }
    for (const auto& id : stations) {
        auto it = nodes.find(id);  // 查找节点        
        if (it != nodes.end()) {  // 如果找到了节点
            Node node = nodes[id];  // 获取对应的节点数据
            quadTree2.insert(id, node); 
        }
    }
    for (const auto& id : busStops) {
        auto it = nodes.find(id.first);  // 查找节点        
        if (it != nodes.end()) {  // 如果找到了节点
            Node node = nodes[id.first];  // 获取对应的节点数据
            quadTree3.insert(id.first, node); 
        }
    }
    std::vector<std::pair<long long, Node>> res;
    for (const auto& stop : busStops) {
        double min_distance = std::numeric_limits<double>::infinity();
        long long id = quadTree.findNearest(stop.second.first.lat, stop.second.first.lon, min_distance);
        res.push_back(std::make_pair(id, stop.second.first));
    }
    for (const auto& one : res) {
        long long id = one.first;
        if (!busStops.count(id)) {
            busStops[id] = std::make_pair(one.second, busStops[id].second);
        }
    }

    for(const auto& name: busStops){
        busgraph.addnames(name.first,name.second.first,name.second.second);
    }

    // Add bus edges to graph
    for (const auto& busway : busways) {
        long long id1 = std::get<0>(busway);
        long long id2 = std::get<1>(busway);
        std::string routeRef = std::get<2>(busway);
        std::string routeColour = std::get<3>(busway);
        double distance = haversine(nodes[id1].lat, nodes[id1].lon, nodes[id2].lat, nodes[id2].lon);
        if(busStops.find(id1) != busStops.end()) busgraph.addNode(id1, Point(nodes[id1].lat, nodes[id1].lon), true);
        else busgraph.addNode(id1, Point(nodes[id1].lat, nodes[id1].lon), false);
        if(busStops.find(id2) != busStops.end()) busgraph.addNode(id2, Point(nodes[id2].lat, nodes[id2].lon), true);
        else busgraph.addNode(id2, Point(nodes[id2].lat, nodes[id2].lon), false);
        busgraph.addEdge(id1, id2, distance, routeRef, routeColour);
    }
    std::vector<std::vector<Point>> restrictedPolygons;
    
    crow::SimpleApp app;

    CROW_ROUTE(app, "/api/polygon")
    .methods("GET"_method)([&](const crow::request& req) {
        restrictedPolygons.clear();
        std::vector<Point> polygon;
        for (int i = 0; req.url_params.get(("points[" + std::to_string(i) + "][lat]").c_str()); ++i) {
            double lat = std::stod(req.url_params.get(("points[" + std::to_string(i) + "][lat]").c_str()));
            double lon = std::stod(req.url_params.get(("points[" + std::to_string(i) + "][lon]").c_str()));
            polygon.push_back({lat, lon});
        }
        restrictedPolygons.push_back(polygon);

        return crow::response(200);
    });

    app.route_dynamic("/shortest_path")
    .methods("GET"_method)([&](const crow::request& req) {
        // 获取传递的经纬度参数
        double start_lat = std::stod(req.url_params.get("start_lat"));
        double start_lon = std::stod(req.url_params.get("start_lon"));
        double end_lat = std::stod(req.url_params.get("end_lat"));
        double end_lon = std::stod(req.url_params.get("end_lon"));
        std::string mode = req.url_params.get("mode"); // 获取出行方式
        std::string algorithm = req.url_params.get("algorithm"); // 获取算法选择

        double min_distance1 = std::numeric_limits<double>::infinity();
        double min_distance2 = std::numeric_limits<double>::infinity();
        // 查找最邻近的起始节点和终止节点
        long long startNodeId = quadTree.findNearest(start_lat, start_lon, min_distance1);
        long long endNodeId = quadTree.findNearest(end_lat, end_lon, min_distance2);

        // 记录开始时间
        auto start_time = std::chrono::high_resolution_clock::now();

        std::vector<std::tuple<Point, std::string, std::string>> path;
        if (mode == "subway") {
            double min_distance3 = std::numeric_limits<double>::infinity();
            double min_distance4 = std::numeric_limits<double>::infinity();
            long long firstarrival = quadTree2.findNearest(start_lat, start_lon, min_distance3);
            long long lastarrival = quadTree2.findNearest(end_lat, end_lon, min_distance4);
            double min_distance1 = std::numeric_limits<double>::infinity();
            double min_distance2 = std::numeric_limits<double>::infinity();
            long long firstdest = quadTree.findNearest(nodes[firstarrival].lat, nodes[firstarrival].lon, min_distance1);
            long long lastdest = quadTree.findNearest(nodes[lastarrival].lat, nodes[lastarrival].lon, min_distance2);
            std::cout << firstarrival << " " << lastarrival << std::endl;
            std::cout << firstdest << " " << lastdest << std::endl;
            if (nodes.find(firstarrival) == nodes.end() || nodes.find(lastarrival) == nodes.end()) {
                std::cout << "error" << std::endl;
            }
            std::vector<std::tuple<Point, std::string, std::string>> path1 = graph.ShortestPath(startNodeId, firstdest, 2, restrictedPolygons);
            std::cout << "path1 size: " << path1.size() << std::endl;
            std::vector<std::tuple<Point, std::string, std::string>> path2;
            if(algorithm == "dijkstra") {
                path2 = subwaygraph.dijkstra(firstarrival, lastarrival);
            } else if(algorithm == "astar") {
                path2 = subwaygraph.astarshortestpath(firstarrival, lastarrival);
            } else if(algorithm == "bidirectional_astar") {
                path2 = subwaygraph.ShortestPath(firstarrival, lastarrival);
            }
            std::cout << "path2 size: " << path2.size() << std::endl;
            std::vector<std::tuple<Point, std::string, std::string>> path3 = graph.ShortestPath(lastdest, endNodeId, 2, restrictedPolygons);

            // 合并 path1
            path.insert(path.end(), path1.begin(), path1.end());

            // 合并 path2，去掉 path2 的第一个点以避免重复
            if (!path2.empty()) {
                path.insert(path.end(), path2.begin(), path2.end());
            }

            // 合并 path3，去掉 path3 的第一个点以避免重复
            if (!path3.empty()) {
                path.insert(path.end(), path3.begin(), path3.end());
            }
        } else if (mode == "bus") {
            double min_distance3 = std::numeric_limits<double>::infinity();
            double min_distance4 = std::numeric_limits<double>::infinity();
            long long firstarrival = quadTree3.findNearest(start_lat, start_lon, min_distance3);
            long long lastarrival = quadTree3.findNearest(end_lat, end_lon, min_distance4);
            double min_distance1 = std::numeric_limits<double>::infinity();
            double min_distance2 = std::numeric_limits<double>::infinity();
            long long firstdest = quadTree.findNearest(nodes[firstarrival].lat, nodes[firstarrival].lon, min_distance1);
            long long lastdest = quadTree.findNearest(nodes[lastarrival].lat, nodes[lastarrival].lon, min_distance2);
            std::cout << firstarrival << " " << lastarrival << std::endl;
            std::cout << firstdest << " " << lastdest << std::endl;
            if (nodes.find(firstarrival) == nodes.end() || nodes.find(lastarrival) == nodes.end()) {
                std::cout << "error" << std::endl;
            }
            std::vector<std::tuple<Point, std::string, std::string>> path1 = graph.ShortestPath(startNodeId, firstdest, 2, restrictedPolygons);
            std::cout << "path1 size: " << path1.size() << std::endl;
            std::vector<std::tuple<Point, std::string, std::string>> path2 = busgraph.ShortestPath(firstarrival, lastarrival);
            std::cout << "path2 size: " << path2.size() << std::endl;
            std::vector<std::tuple<Point, std::string, std::string>> path3 = graph.ShortestPath(lastdest, endNodeId, 2, restrictedPolygons);

            // 合并 path1
            path.insert(path.end(), path1.begin(), path1.end());

            // 合并 path2，去掉 path2 的第一个点以避免重复
            if (!path2.empty()) {
                path.insert(path.end(), path2.begin(), path2.end());
            }

            // 合并 path3，去掉 path3 的第一个点以避免重复
            if (!path3.empty()) {
                path.insert(path.end(), path3.begin(), path3.end());
            }
        } else {
            if (algorithm == "dijkstra") {
                path = graph.dijkstra(startNodeId, endNodeId, mode == "walking" ? 2 : mode == "cycling" ? 1 : mode == "driving" ? 3 : 2, restrictedPolygons);
            } else if (algorithm == "astar") {
                path = graph.astargetshortest(startNodeId, endNodeId, mode == "walking" ? 2 : mode == "cycling" ? 1 : mode == "driving" ? 3 : 2, restrictedPolygons);
            } else if (algorithm == "bidirectional_astar") {
                path = graph.ShortestPath(startNodeId, endNodeId, mode == "walking" ? 2 : mode == "cycling" ? 1 : mode == "driving" ? 3 : 2, restrictedPolygons);
            }
        }

        // 记录结束时间
        auto end_time = std::chrono::high_resolution_clock::now();

        // 计算时间差并转换为毫秒
        auto duration = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        std::cout << "最短路算法运行时间：" << duration << " 毫秒" << std::endl;
        restrictedPolygons.clear();
        // 创建结果对象并返回
        json path_array = json::array();
        for (const auto& p : path) {
            path_array.push_back({{"lat", std::get<0>(p).lat}, {"lon", std::get<0>(p).lon}, {"color", std::get<1>(p)}, {"name", std::get<2>(p)}});
        }
        json result;
        result["path"] = path_array;

        std::string output = result.dump();

        crow::response res(output);
        res.code = 200;
        res.add_header("Access-Control-Allow-Origin", "*");
        res.add_header("Content-Type", "application/json");
        return res;
    });

    // 启动 HTTP 服务
    app.port(18080).multithreaded().run();
    return 0;
}