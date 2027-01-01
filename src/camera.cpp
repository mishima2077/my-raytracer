#include "camera.h"
#include "interval.h"
#include "ray.h"
#include "hittable.h"
#include "material.h"
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <SDL3/SDL.h>

bool camera::render(std::ostream& output_file, const hittable& world) {
    initialize();

    if (!sdl_win.initialize("my_raytracer", image_width, image_height)) {
        std::cerr << "SDL window initialization failed, terminating the render" << std::endl;
        return false;
    }

    // Data buffer, RGBA
    std::vector<uint8_t> buffer(image_width * image_height * 4, 0);

    bool terminated = false;

    uint64_t current, prev;

    current = prev = SDL_GetTicks();

    auto render_start = std::chrono::steady_clock::now();

    for (int j = 0; j < image_height; ++j) {
        std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
        if (sdl_win.should_close) {
            terminated = true;
            break;
        } 

        for (int i = 0; i < image_width; ++i) {
            size_t index = (j * image_width + i) * 4;
            color pixel_color(0, 0, 0);

            for (int s = 0; s < samples_per_pixel; ++s) {
                ray r = get_ray(i, j);
                pixel_color += ray_color(r, max_depth, world);
            }
            pixel_color *= pixel_samples_scale;
            write_color(buffer, index, pixel_color);
        }

        sdl_win.update_row(j, buffer);
        current = SDL_GetTicks();

        // 16ms, approx 60fps
        if (current - prev > 16) {
            prev = current;
            sdl_win.poll_events();
            sdl_win.draw();
            sdl_win.swap_buffers();
        }
    }

    sdl_win.draw();
    sdl_win.swap_buffers();
    
    auto render_end = std::chrono::steady_clock::now();

    if (!terminated) {
        double elapsed_seconds = std::chrono::duration<double>(render_end - render_start).count();
        write_buffer_to_file(output_file, buffer, image_width, image_height);
        std::clog << "\rDone in " << std::fixed << std::setprecision(3) << elapsed_seconds << "s.           \n";
    } else {
        std::cout << "\r\nRender terminated.    \n";
        return false;
    }

    // Enable vsync for idle loop
    SDL_GL_SetSwapInterval(1);

    while (!sdl_win.should_close) {
        sdl_win.poll_events();
        SDL_Delay(16);
    }

    return true;
}


void camera::initialize() {
    // Calculate image height
    image_height = int(image_width / aspect_ratio);
    image_height = (image_height < 1) ? 1 : image_height;

    pixel_samples_scale = 1.0 / samples_per_pixel;

    center = lookfrom;

    auto theta = degrees_to_radians(vfov);
    auto h = std::tan(theta/2) * focus_dist;
    auto viewport_height = 2 * h;
    auto viewport_width = viewport_height * (double(image_width) / image_height);

    // Calculate camera basis vectors
    w = unit_vector(lookfrom - lookat);
    u = unit_vector(cross(vup, w));
    v = cross(w, u);

    // Calculate viewport vectors
    auto viewport_u = viewport_width * u;
    auto viewport_v = viewport_height * -v;

    // Calculate pixel deltas
    pixel_delta_u = viewport_u / image_width;
    pixel_delta_v = viewport_v / image_height;

    // Calculate upper left pixel location
    auto viewport_upper_left = center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
    pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

    // Calculate camera defocus disk basis vectors
    auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
    defocus_disk_u = u * defocus_radius;
    defocus_disk_v = v * defocus_radius;
}


ray camera::get_ray(int i, int j) const {
    // Construct a ray origination from the defocus disk and directed at a 
    // randomly  sampled point around the pixel location i, j.

    auto offset = sample_square();
    auto pixel_sample = pixel00_loc
                      + ((i + offset.x()) * pixel_delta_u)
                      + ((j + offset.y()) * pixel_delta_v);

    // Ray from center to random sample
    auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
    auto ray_direction = pixel_sample - ray_origin;
    auto ray_time = random_double();

    return ray(ray_origin, ray_direction, ray_time);
}

vec3 camera::sample_square() const {
    // Returns the vector to a random point in the [-.5, -.5] - [.5, .5] unit square
    return vec3(random_double() - 0.5, random_double() - 0.5, 0.0);
}

point3 camera::defocus_disk_sample() const {
    // Returns a random point in the camera defocus disk.
    auto p = random_in_unit_disk();
    return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
}

color camera::ray_color(const ray& r, int depth, const hittable& world) const {
    if (depth <= 0)
        return color(0, 0, 0);

    hit_record rec;
    // 0.001 is given to fix shadow acne problem
    if (world.hit(r, interval(0.001, infinity), rec)) {
        ray scattered;
        color attenuation;
        if (rec.mat->scatter(r, rec, attenuation, scattered)) 
            return attenuation * ray_color(scattered, depth-1, world);
        return color(0, 0, 0);
    }

    auto unit_direction = unit_vector(r.direction());
    auto a = 0.5*(unit_direction.y() + 1.0);
    return (1.0-a)*color(1.0, 1.0, 1.0) + a*color(0.5, 0.7, 1.0);
}
