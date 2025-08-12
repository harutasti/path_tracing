#pragma once
#include "ray.h"
#include "scene.h"
#include "material.h"
#include <random>

class PathTracer {
public:
    Color trace_ray(const Ray& r, const HittableList& world, int depth) {
        HitRecord rec;

        // Ray depth limit
        if (depth <= 0)
            return Color(0, 0, 0);

        // Check for intersection
        if (world.hit(r, 0.001, infinity, rec)) {
            Ray scattered;
            Color attenuation;
            Color emitted = rec.mat_ptr->emitted();

            if (rec.mat_ptr->scatter(r, rec, attenuation, scattered)) {
                Color scattered_color = trace_ray(scattered, world, depth - 1);
                return emitted + Color(attenuation.x * scattered_color.x,
                                     attenuation.y * scattered_color.y,
                                     attenuation.z * scattered_color.z);
            }
            return emitted;
        }

        // No sky background for Cornell Box - just black
        return Color(0, 0, 0);
    }

    void write_color(std::ostream& out, Color pixel_color, int samples_per_pixel) {
        double r = pixel_color.x;
        double g = pixel_color.y;
        double b = pixel_color.z;

        // Divide by number of samples and gamma-correct
        double scale = 1.0 / samples_per_pixel;
        r = std::sqrt(scale * r);
        g = std::sqrt(scale * g);
        b = std::sqrt(scale * b);

        // Write the translated [0,255] value of each color component
        out << static_cast<int>(256 * clamp(r, 0.0, 0.999)) << ' '
            << static_cast<int>(256 * clamp(g, 0.0, 0.999)) << ' '
            << static_cast<int>(256 * clamp(b, 0.0, 0.999)) << '\n';
    }
};