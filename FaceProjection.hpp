#pragma once

#include <stdint.h>

struct HeadPose;

namespace FaceProjection
{
    constexpr int Width = 128;
    constexpr int Height = 64;

    // Буфер SH1106: каждый байт хранит восемь вертикальных пикселей.
    void apply(uint8_t* frame, const HeadPose& pose);
}
