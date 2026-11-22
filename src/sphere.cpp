#include "sphere.h"
#include "ray.h"
#include "vec3.h"
#include <cmath>

bool sphere::hit(const ray& r, interval ray_t, hit_record& rec) const {
    auto current_center = center.at(r.time());
    auto center_vector = (current_center - r.origin());
    auto a = r.direction().length_squared();
    // Simplified for b = -2h
    auto h = dot(r.direction(), center_vector);
    auto c = center_vector.length_squared() - radius * radius;

    auto discriminant = h*h - a*c;
    if (discriminant < 0)
        return false;

    auto sqrtd = std::sqrt(discriminant);
    auto root = (h - sqrtd) / a;

    // If the smaller hit is not within desired range, try with the other
    if (!ray_t.surrounds(root)) {
        root  = (h + sqrtd) / a;
        if (!ray_t.surrounds(root)) {
            return false;
        }
    }

    rec.t = root;
    rec.p = r.at(root);
    auto outward_normal = (rec.p - current_center) / radius;
    rec.set_face_normal(r, outward_normal);
    rec.mat = mat;

    return true;
} 
