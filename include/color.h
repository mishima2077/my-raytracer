#pragma once

#include "vec3.h"
#include <iostream>
#include <vector>
#include <cstdint>

using color = vec3;

// TODO: Function is not safe, possible out of bounds access. 
void write_color(std::vector<uint8_t>& buf, size_t index, const color& pixel_color);

void write_buffer_to_file(std::ostream& out, const std::vector<uint8_t>& buf, int width, int height);
