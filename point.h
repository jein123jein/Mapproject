#ifndef POINT_H
#define POINT_H

struct Point {
    double lat;
    double lon;

    Point() : lat(0), lon(0) {}
    Point(double lat, double lon) : lat(lat), lon(lon) {}
};

#endif // POINT_H
