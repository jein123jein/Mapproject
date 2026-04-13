#ifndef DISTANCE_H
#define DISTANCE_H

#include <cmath>

const double R = 6371.0; // 地球半径，单位：千米
const double DEG_TO_RAD = M_PI / 180.0;

double haversine(double lat1, double lon1, double lat2, double lon2);

#endif
