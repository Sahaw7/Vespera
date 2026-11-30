#include "face_projection.hpp"
#include "../animation/animation.hpp"

#include <math.h>
#include <string.h>

namespace
{
// Rotate each screen slice around the axis at the base of its arc
// The arc center protrudes forward and moves farther than its edges
template <int SIZE>
void map_arc(float degrees, int8_t (&source_at)[SIZE])
{
    constexpr float HALF = SIZE * 0.5f;
    constexpr float RADIUS = HALF * 1.16f;

    // Subtract the depth at the rim so each circular slice starts and ends at zero depth
    const float base_depth = sqrtf(RADIUS * RADIUS - HALF * HALF);

    const float radians = degrees * 0.017453293f;
    const float sine = sinf(radians);
    const float cosine = cosf(radians);

    memset(source_at, -1, sizeof(source_at));
    int first = lroundf(HALF - HALF * cosine);

    for (int source = 0; source < SIZE; ++source)
    {
        const float edge = source + 1 - HALF;
        const float depth = sqrtf(RADIUS * RADIUS - edge * edge) - base_depth;
        // Rotate the edge and its depth, then keep the screen-axis component
        const int end = lroundf(HALF + edge * cosine + depth * sine);
        // Project pixel boundaries so adjacent sections meet without gaps
        for (; first < end && first < SIZE; ++first)
            source_at[first] = source;
    }
}
}

void face_projection::apply(uint8_t* frame, const head_pose& pose)
{
    if (pose.yaw_degrees == 0 && pose.pitch_degrees == 0)
        return;

    int8_t source_x[WIDTH], source_y[HEIGHT];
    // Approximate a curved face with separate inverse lookup tables for yaw and pitch
    // Each destination coordinate maps back to its source pixel or stays blank
    map_arc(pose.yaw_degrees, source_x);
    map_arc(pose.pitch_degrees, source_y);

    uint8_t projected[WIDTH * HEIGHT / 8]{};
    // Resample into a separate buffer so writes cannot overwrite unread source pixels
    for (int y = 0; y < HEIGHT; ++y)
    {
        const int sy = source_y[y];
        if (sy < 0)
            continue;

        const uint8_t* source_page = frame + (sy / 8) * WIDTH;
        uint8_t* target_page = projected + (y / 8) * WIDTH;
        const uint8_t source_bit = 1u << (sy % 8);
        const uint8_t target_bit = 1u << (y % 8);

        for (int x = 0; x < WIDTH; ++x)
        {
            const int sx = source_x[x];
            if (sx >= 0 && (source_page[sx] & source_bit))
                target_page[x] |= target_bit;
        }
    }

    memcpy(frame, projected, sizeof(projected));
}
