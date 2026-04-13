#ifndef QUADTREE_H
#define QUADTREE_H

#include <cmath>
#include <unordered_map>
#include <vector>
#include "distance.h"
#include "osm_parser.h"


// 四叉树节点
struct QuadtreeNode {
    double min_lat, max_lat, min_lon, max_lon;  // 当前区域的边界
    std::vector<std::pair<long long, Node>> points;  // 当前区域内的点
    QuadtreeNode *nw, *ne, *sw, *se;  // 四个子区域指针
    long long count = 0;
    QuadtreeNode(double min_lat, double max_lat, double min_lon, double max_lon);
    // 插入点，如果当前区域已经满，递归分割
    void insert(long long id, const Node& node);
    // 分割区域
    void subdivide();
    // 查找最近点
   long long findNearest(double target_lat, double target_lon, double& min_distance);
   double calculateBoundingBoxDistance(double target_lat, double target_lon, double min_lat, double max_lat, double min_lon, double max_lon);
};


#endif // QUADTREE_H
