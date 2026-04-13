#include "distance.h"

double haversine(double lat1, double lon1, double lat2, double lon2) {
    // 转换为弧度
    lat1 *= DEG_TO_RAD;
    lon1 *= DEG_TO_RAD;
    lat2 *= DEG_TO_RAD;
    lon2 *= DEG_TO_RAD;

    // 差值
    double dLat = lat2 - lat1;
    double dLon = lon2 - lon1;

    // Haversine公式
    double sinLat = std::sin(dLat / 2);
    double sinLon = std::sin(dLon / 2);
    double a = sinLat * sinLat +
               std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
    double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));

    return R * c;
}
