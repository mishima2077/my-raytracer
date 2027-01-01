#pragma once

#include "hittable.h"
#include "interval.h"
#include "ray.h"

#include <cmath>

class sphere: public hittable {
public:
    // Stationary sphere
    sphere(const point3& center, double radius, std::shared_ptr<material> mat):
        center(center, vec3(0, 0, 0)), radius(std::fmax(0, radius)), mat(mat) 
    {
        auto rvec = vec3(this->radius, this->radius, this->radius);
        bbox = aabb(center - rvec, center + rvec);
    }

    // Moving Sphere
    sphere(const point3& center1, const point3& center2, double radius, std::shared_ptr<material> mat):
        center(center1, center2 - center1), radius(std::fmax(0, radius)), mat(mat) 
    {
        auto rvec = vec3(this->radius, this->radius, this->radius);
        aabb box1(center.at(0) - rvec, center.at(0) + rvec);
        aabb box2(center.at(1) - rvec, center.at(1) + rvec);
        bbox = aabb(box1, box2);
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override;

    aabb bounding_box() const override { return bbox; }

private:
    ray center;
    double radius;
    std::shared_ptr<material> mat;
    aabb bbox;
};
