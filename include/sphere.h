#pragma once

#include "hittable.h"
#include "interval.h"
#include "ray.h"

class sphere: public hittable {
public:
    // Stationary sphere
    sphere(const point3& center, double radius, std::shared_ptr<material> mat):
        center(center, vec3(0, 0, 0)), radius(radius), mat(mat) {}

    // Moving Sphere
    sphere(const point3& center1, const point3& center2, double radius, std::shared_ptr<material> mat):
        center(center1, center2 - center1), radius(radius), mat(mat) {}

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override;

private:
    ray center;
    double radius;
    std::shared_ptr<material> mat;
};
