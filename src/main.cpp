#include <iostream>
#include <fstream>
#include <random>
#include <chrono>
#include <iomanip>
#include "pathtracer.h"
#include "camera.h"
#include "scene.h"
#include "sphere.h"
#include "triangle.h"
#include "material.h"

#ifdef _OPENMP
#include <omp.h>
#endif

HittableList create_cornell_box() {
    HittableList world;

    auto red = std::make_shared<Lambertian>(Color(0.65, 0.05, 0.05));
    auto white = std::make_shared<Lambertian>(Color(0.73, 0.73, 0.73));
    auto green = std::make_shared<Lambertian>(Color(0.12, 0.45, 0.15));
    auto light = std::make_shared<DiffuseLight>(Color(15, 15, 15));

    // Cornell Box walls (using triangles)
    // Left wall (red) - two triangles
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, -2.75), Point3(-2.75, 0, 2.75), Point3(-2.75, 5.5, 2.75), red));
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, -2.75), Point3(-2.75, 5.5, 2.75), Point3(-2.75, 5.5, -2.75), red));

    // Right wall (green) - two triangles  
    world.add(std::make_shared<Triangle>(
        Point3(2.75, 0, -2.75), Point3(2.75, 5.5, -2.75), Point3(2.75, 5.5, 2.75), green));
    world.add(std::make_shared<Triangle>(
        Point3(2.75, 0, -2.75), Point3(2.75, 5.5, 2.75), Point3(2.75, 0, 2.75), green));

    // Floor (white) - two triangles
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, -2.75), Point3(2.75, 0, -2.75), Point3(2.75, 0, 2.75), white));
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, -2.75), Point3(2.75, 0, 2.75), Point3(-2.75, 0, 2.75), white));

    // Ceiling (white) - two triangles
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 5.5, -2.75), Point3(2.75, 5.5, 2.75), Point3(2.75, 5.5, -2.75), white));
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 5.5, -2.75), Point3(-2.75, 5.5, 2.75), Point3(2.75, 5.5, 2.75), white));

    // Back wall (white) - two triangles
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, 2.75), Point3(2.75, 0, 2.75), Point3(2.75, 5.5, 2.75), white));
    world.add(std::make_shared<Triangle>(
        Point3(-2.75, 0, 2.75), Point3(2.75, 5.5, 2.75), Point3(-2.75, 5.5, 2.75), white));

    // Light (ceiling light) - smaller area light made with triangles
    world.add(std::make_shared<Triangle>(
        Point3(-1, 5.49, -1), Point3(1, 5.49, -1), Point3(1, 5.49, 1), light));
    world.add(std::make_shared<Triangle>(
        Point3(-1, 5.49, -1), Point3(1, 5.49, 1), Point3(-1, 5.49, 1), light));

    // Glass ball (left)
    auto glass = std::make_shared<Dielectric>(1.5);
    world.add(std::make_shared<Sphere>(Point3(-1.4, 1.2, 0), 1.2, glass));
    
    // Metal ball (right)
    auto metal = std::make_shared<Metal>(Color(0.8, 0.8, 0.8), 0.0);  // 完全な鏡面
    world.add(std::make_shared<Sphere>(Point3(1.4, 1.2, 0), 1.2, metal));

    return world;
}

int main() {
    // Image settings
    const double aspect_ratio = 16.0 / 9.0;
    const int image_width = 800;
    const int image_height = static_cast<int>(image_width / aspect_ratio);
    const int samples_per_pixel = 100000;  // テスト用に減らす
    const int max_depth = 50;

    // World
    HittableList world = create_cornell_box();

    // Camera
    Point3 lookfrom(0, 2.75, -13);  // もっと後ろに下がる
    Point3 lookat(0, 2.75, 0);
    Vec3 vup(0, 1, 0);
    double dist_to_focus = 13.0;
    double aperture = 0.0;

    Camera cam(lookfrom, lookat, vup, 40, aspect_ratio, aperture, dist_to_focus);  // 視野角を広げる

    // Path tracer
    PathTracer tracer;

    // Render
    std::ofstream file("output.ppm");
    file << "P3\n" << image_width << ' ' << image_height << "\n255\n";

    auto start_time = std::chrono::high_resolution_clock::now();

    #ifdef _OPENMP
    std::cout << "Rendering with OpenMP (" << omp_get_max_threads() << " threads)...\n";
    #else
    std::cout << "Rendering (single-threaded)...\n";
    #endif

    std::vector<Color> framebuffer(image_width * image_height);
    
    #pragma omp parallel for
    for (int j = 0; j < image_height; ++j) {
        if (j % 10 == 0) {
            #pragma omp critical
            {
                std::cerr << "\rProgress: " << (j * 100 / image_height) << "%" << std::flush;
            }
        }
        
        for (int i = 0; i < image_width; ++i) {
            Color pixel_color(0, 0, 0);
            thread_local std::random_device rd;
            thread_local std::mt19937 gen(rd());
            thread_local std::uniform_real_distribution<> dis(0.0, 1.0);
            
            for (int s = 0; s < samples_per_pixel; ++s) {
                double u = (i + dis(gen)) / (image_width - 1);
                double v = (j + dis(gen)) / (image_height - 1);
                Ray r = cam.get_ray(u, v);
                pixel_color += tracer.trace_ray(r, world, max_depth);
            }
            
            framebuffer[j * image_width + i] = pixel_color;
        }
    }
    
    std::cerr << "\rProgress: 100%\n";
    
    // Write the framebuffer to file
    for (int j = image_height - 1; j >= 0; --j) {
        for (int i = 0; i < image_width; ++i) {
            tracer.write_color(file, framebuffer[j * image_width + i], samples_per_pixel);
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

    std::cerr << "\nDone. Rendering took " << duration.count() << " seconds.\n";
    std::cerr << "Output written to output.ppm\n";

    file.close();
    return 0;
}