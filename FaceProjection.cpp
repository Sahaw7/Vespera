#include "FaceProjection.hpp"
#include "Animation.hpp"
#include <math.h>
#include <string.h>

namespace
{
    // В каждом сечении экрана поворачиваем дугу вокруг оси у её основания.
    // Центр дуги выступает вперёд, поэтому движется дальше краёв.
    template <int Size>
    void mapArc(float degrees, int8_t (&sourceAt)[Size])
    {
        constexpr float half = Size * 0.5f;
        constexpr float radius = half * 1.16f;
        const float baseDepth = sqrtf(radius * radius - half * half);
        const float radians = degrees * 0.017453293f;
        const float sine = sinf(radians);
        const float cosine = cosf(radians);

        memset(sourceAt, -1, sizeof(sourceAt));
        int first = lroundf(half - half * cosine);
        for (int source = 0; source < Size; ++source)
        {
            const float edge = source + 1 - half;
            const float depth = sqrtf(radius * radius - edge * edge) - baseDepth;
            const int end = lroundf(half + edge * cosine + depth * sine);
            // Проецируем границы пикселя: соседние участки стыкуются без дыр.
            for (; first < end && first < Size; ++first)
                sourceAt[first] = source;
        }
    }
}

void FaceProjection::apply(uint8_t* frame, const HeadPose& pose)
{
    if (pose.yawDegrees == 0 && pose.pitchDegrees == 0)
        return;

    int8_t sourceX[Width], sourceY[Height];
    mapArc(pose.yawDegrees, sourceX);
    mapArc(pose.pitchDegrees, sourceY);

    uint8_t projected[Width * Height / 8] = {};
    for (int y = 0; y < Height; ++y)
    {
        const int sy = sourceY[y];
        if (sy < 0)
            continue;
        const uint8_t* sourcePage = frame + (sy / 8) * Width;
        uint8_t* targetPage = projected + (y / 8) * Width;
        const uint8_t sourceBit = 1u << (sy % 8);
        const uint8_t targetBit = 1u << (y % 8);
        for (int x = 0; x < Width; ++x)
        {
            const int sx = sourceX[x];
            if (sx >= 0 && (sourcePage[sx] & sourceBit))
                targetPage[x] |= targetBit;
        }
    }
    memcpy(frame, projected, sizeof(projected));
}
