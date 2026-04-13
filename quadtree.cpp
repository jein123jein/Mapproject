#include "quadtree.h"
#include <iostream>
#include <limits>
#include <queue>

// 四叉树节点构造函数
QuadtreeNode::QuadtreeNode(double min_lat, double max_lat, double min_lon, double max_lon)
    : min_lat(min_lat), max_lat(max_lat), min_lon(min_lon), max_lon(max_lon),
      nw(nullptr), ne(nullptr), sw(nullptr), se(nullptr) {}

void QuadtreeNode::insert(long long id, const Node& node) {
    // 检查点是否在当前节点范围内
    if (node.lat < min_lat || node.lat > max_lat || node.lon < min_lon || node.lon > max_lon) {
        return; // 点不在范围内，直接返回
    }

    // 当前节点未满，直接插入
    if (count < 1000) {
        points.push_back(std::make_pair(id, node));
        count++;
        return;
    }

    // 当前节点已满，需分割并插入子节点
    if (nw == nullptr) subdivide();

    // 根据点的经纬度决定插入到哪个子节点
    double mid_lat = (min_lat + max_lat) / 2;
    double mid_lon = (min_lon + max_lon) / 2;

    if (node.lat >= mid_lat) {
        if (node.lon >= mid_lon) {
            if (ne) ne->insert(id, node);
        } else {
            if (nw) nw->insert(id, node);
        }
    } else {
        if (node.lon >= mid_lon) {
            if (se) se->insert(id, node);
        } else {
            if (sw) sw->insert(id, node);
        }
    }
}

void QuadtreeNode::subdivide() {
    double mid_lat = (min_lat + max_lat) / 2;
    double mid_lon = (min_lon + max_lon) / 2;

    // 分配子节点并检查内存分配是否成功
    nw = new  QuadtreeNode(mid_lat, max_lat, min_lon, mid_lon);
    ne = new  QuadtreeNode(mid_lat, max_lat, mid_lon, max_lon);
    sw = new  QuadtreeNode(min_lat, mid_lat, min_lon, mid_lon);
    se = new  QuadtreeNode(min_lat, mid_lat, mid_lon, max_lon);

    if (!nw || !ne || !sw || !se) {
        std::cerr << "Memory allocation failed during subdivision!" << std::endl;
        delete nw; nw = nullptr;
        delete ne; ne = nullptr;
        delete sw; sw = nullptr;
        delete se; se = nullptr;
        std::terminate(); // 停止程序，防止非法操作
    }

    // 将当前节点中的点分散到子节点中
    for (const auto& point : points) {
        insert(point.first, point.second);
    }
    points.clear(); // 清空当前节点的点
}

long long QuadtreeNode::findNearest(double target_lat, double target_lon, double& min_distance) {
    long long nearest_id = -1;
    // 如果是叶子节点，直接在当前节点的点中寻找最近的点
    if (nw == nullptr) {
        for (const auto& point : points) {
            double distance = haversine(target_lat, target_lon, point.second.lat, point.second.lon);
            if (distance < min_distance) {
                min_distance = distance;
                nearest_id = point.first;
            }
        }
        return nearest_id;
    }

    // 如果不是叶子节点，先定位目标点所在的子节点
    QuadtreeNode* primary_child = nullptr;
    double mid_lat = (min_lat + max_lat) / 2;
    double mid_lon = (min_lon + max_lon) / 2;

    if (target_lat >= mid_lat && target_lon >= mid_lon) {
        primary_child = ne;
    } else if (target_lat >= mid_lat && target_lon < mid_lon) {
        primary_child = nw;
    } else if (target_lat < mid_lat && target_lon >= mid_lon) {
        primary_child = se;
    } else if (target_lat < mid_lat && target_lon < mid_lon) {
        primary_child = sw;
    }
    
    // 递归搜索目标点所在的子节点
    if (primary_child) {
        long long child_nearest_id = primary_child->findNearest(target_lat, target_lon, min_distance);
        if (child_nearest_id != -1) {
            nearest_id = child_nearest_id;
        }
    }

    // 检查其他子节点是否需要搜索
    std::vector<QuadtreeNode*> other_children = {nw, ne, sw, se};
    for (QuadtreeNode* child : other_children) {
        if (child == nullptr || child == primary_child) continue;

        // 计算目标点到子节点包围盒的最小距离
        double box_distance = calculateBoundingBoxDistance(target_lat, target_lon, child->min_lat, child->max_lat, child->min_lon, child->max_lon);

        // 如果包围盒的最小距离小于当前最小距离，递归搜索
        if (box_distance < min_distance) {
            long long child_nearest_id = child->findNearest(target_lat, target_lon, min_distance);
            if (child_nearest_id != -1) {
                nearest_id = child_nearest_id;
            }
        }
    }

    return nearest_id;
}

// 计算目标点到矩形包围盒的最小距离
double QuadtreeNode::calculateBoundingBoxDistance(double target_lat, double target_lon, double min_lat, double max_lat, double min_lon, double max_lon) {
    double clamped_lat = std::max(min_lat, std::min(max_lat, target_lat));
    double clamped_lon = std::max(min_lon, std::min(max_lon, target_lon));
    return haversine(target_lat, target_lon, clamped_lat, clamped_lon);
}
