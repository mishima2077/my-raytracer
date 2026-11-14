#include "color.h"
#include "interval.h"

static inline double linear_to_gamma(double linear) {
    if (linear > 0)
        return std::sqrt(linear);

    return 0;
}

int color_to_byte(float color_channel) {
    auto r = color_channel;

    // Apply a linear to gamma transform for gamma 2
    r = linear_to_gamma(r);

    // Translate the [0,1] component values to the byte range [0,255].
    static const interval intensity(0.000, 0.999);
    return int(256 * intensity.clamp(r));
}

void write_color(std::vector<uint8_t>& buf, size_t index, const color& pixel_color) {
    auto r = pixel_color.x();
    auto g = pixel_color.y();
    auto b = pixel_color.z();

    // Apply a linear to gamma transform for gamma 2
    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    // Translate the [0,1] component values to the byte range [0,255].
    static const interval intensity(0.000, 0.999);
    buf[index]     = int(256 * intensity.clamp(r));
    buf[index + 1] = int(256 * intensity.clamp(g));
    buf[index + 2] = int(256 * intensity.clamp(b));
    buf[index + 3] = 255;
}

void write_buffer_to_file(std::ostream& out, const std::vector<uint8_t>& buf, int width, int height) {
    out << "P3\n" << width << ' ' << height << "\n255\n";

    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            size_t index = (j * width + i) * 4;

            int rbyte = buf[index];
            int gbyte = buf[index + 1];
            int bbyte = buf[index + 2];

            // Write out the pixel color components.
            out << rbyte << ' ' << gbyte << ' ' << bbyte << '\n';
        }
    }
}
