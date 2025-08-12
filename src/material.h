#pragma once
#include "vec3.h"
#include "ray.h"
#include <memory>
#include <random>

struct HitRecord;

class Material {
public:
    virtual ~Material() = default;
    virtual bool scatter(const Ray& r_in, const HitRecord& rec, 
                        Color& attenuation, Ray& scattered) const = 0;
    virtual Color emitted() const { return Color(0, 0, 0); }
};

class Lambertian : public Material {
public:
    Color albedo;

    Lambertian(const Color& a) : albedo(a) {}

    virtual bool scatter(const Ray& r_in, const HitRecord& rec,
                        Color& attenuation, Ray& scattered) const override {
        Vec3 scatter_direction = rec.normal + random_unit_vector();
        
        if (scatter_direction.near_zero())
            scatter_direction = rec.normal;
        
        scattered = Ray(rec.p, scatter_direction);
        attenuation = albedo;
        return true;
    }
};

class Metal : public Material {
public:
    Color albedo;
    double fuzz;

    Metal(const Color& a, double f) : albedo(a), fuzz(f < 1 ? f : 1) {}

    virtual bool scatter(const Ray& r_in, const HitRecord& rec,
                        Color& attenuation, Ray& scattered) const override {
        Vec3 reflected = reflect(r_in.direction.normalized(), rec.normal);
        scattered = Ray(rec.p, reflected + fuzz * random_in_unit_sphere());
        attenuation = albedo;
        return (dot(scattered.direction, rec.normal) > 0);
    }
};

class Dielectric : public Material {
public:
    double ir; // Index of Refraction

    Dielectric(double index_of_refraction) : ir(index_of_refraction) {}

    virtual bool scatter(const Ray& r_in, const HitRecord& rec,
                        Color& attenuation, Ray& scattered) const override {
        attenuation = Color(1.0, 1.0, 1.0);
        double refraction_ratio = rec.front_face ? (1.0/ir) : ir;

        Vec3 unit_direction = r_in.direction.normalized();
        double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

        bool cannot_refract = refraction_ratio * sin_theta > 1.0;
        Vec3 direction;

        if (cannot_refract || reflectance(cos_theta, refraction_ratio) > random_double()) {
            direction = reflect(unit_direction, rec.normal);
        } else {
            direction = refract(unit_direction, rec.normal, refraction_ratio);
        }

        scattered = Ray(rec.p, direction);
        return true;
    }

private:
    static double reflectance(double cosine, double ref_idx) {
        // Schlick's approximation
        double r0 = (1 - ref_idx) / (1 + ref_idx);
        r0 = r0 * r0;
        return r0 + (1 - r0) * std::pow((1 - cosine), 5);
    }

    static double random_double() {
        thread_local std::random_device rd;
        thread_local std::mt19937 gen(rd());
        thread_local std::uniform_real_distribution<> dis(0.0, 1.0);
        return dis(gen);
    }
};

class DiffuseLight : public Material {
public:
    Color emit;

    DiffuseLight(const Color& c) : emit(c) {}

    virtual bool scatter(const Ray& r_in, const HitRecord& rec,
                        Color& attenuation, Ray& scattered) const override {
        return false;
    }

    virtual Color emitted() const override {
        return emit;
    }
};