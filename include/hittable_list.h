#pragma once

#include "aabb.h"
#include "hittable.h"
#include "interval.h"

#include <memory>
#include <vector>

class hittable_list : public hittable {
  public:
    std::vector<std::shared_ptr<hittable>> objects;

    hittable_list() {}
    hittable_list(std::shared_ptr<hittable> object) { add(object); }

    void clear() {
        objects.clear();
        bbox = aabb();
    }

    void add(std::shared_ptr<hittable> object) {
        objects.push_back(object);
        bbox = aabb(bbox, object->bounding_box());
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override;

    aabb bounding_box() const override { return bbox; }
  private:
    aabb bbox;
};
