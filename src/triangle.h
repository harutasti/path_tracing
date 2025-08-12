#pragma once
#include "sphere.h"
#include <algorithm>

class Triangle : public Hittable {
public:
    Point3 v0, v1, v2;
    Vec3 normal;
    std::shared_ptr<Material> mat_ptr;

    Triangle() {}
    Triangle(const Point3& p0, const Point3& p1, const Point3& p2, std::shared_ptr<Material> m)
        : v0(p0), v1(p1), v2(p2), mat_ptr(m) {
        Vec3 edge1 = v1 - v0;
        Vec3 edge2 = v2 - v0;
        normal = cross(edge1, edge2).normalized();
    }

    virtual bool hit(const Ray& r, double t_min, double t_max, HitRecord& rec) const override {
        // Möller–Trumbore intersection algorithm
        const double EPSILON = 1e-8;
        Vec3 edge1 = v1 - v0;
        Vec3 edge2 = v2 - v0;
        Vec3 h = cross(r.direction, edge2);
        double a = dot(edge1, h);

        if (a > -EPSILON && a < EPSILON)
            return false;

        double f = 1.0 / a;
        Vec3 s = r.origin - v0;
        double u = f * dot(s, h);

        if (u < 0.0 || u > 1.0)
            return false;

        Vec3 q = cross(s, edge1);
        double v = f * dot(r.direction, q);

        if (v < 0.0 || u + v > 1.0)
            return false;

        double t = f * dot(edge2, q);

        if (t > t_min && t < t_max) {
            rec.t = t;
            rec.p = r.at(t);
            rec.set_face_normal(r, normal);
            rec.mat_ptr = mat_ptr;
            return true;
        }

        return false;
    }
};