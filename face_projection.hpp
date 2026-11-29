#pragma once

#include <stdint.h>

struct head_pose;

namespace face_projection
{
constexpr int WIDTH = 128;
constexpr int HEIGHT = 64;

// The SH1106 buffer stores eight vertical pixels in each byte
void apply(uint8_t* frame, const head_pose& pose);
}
