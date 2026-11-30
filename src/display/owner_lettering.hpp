#pragma once

#include <stdint.h>

class owner_lettering
{
public:
    static constexpr int HEIGHT = 6;
    static constexpr int WIDTH = 118;

    struct bitmap
    {
        uint8_t pixels[HEIGHT * ((WIDTH + 7) / 8)]{};
    };

    static constexpr bitmap make(const char* text)
    {
        constexpr int LETTER_WIDTH = 5;
        constexpr int STRIDE = (WIDTH + 7) / 8;
        bitmap result{};

        for (int x = 0; *text && x + LETTER_WIDTH <= WIDTH; x += LETTER_WIDTH + 1)
        {
            const char letter = *text++;
            while ((static_cast<uint8_t>(*text) & 0xc0) == 0x80)
                ++text;

            const bool lowercase = letter >= 'a' && letter <= 'z';
            const char symbol = lowercase ? static_cast<char>(letter - 'a' + 'A') : letter;
            const uint32_t rows = glyph(symbol);
            const bool tall = symbol >= 'A' && symbol <= 'Z';

            for (int y = tall ? 0 : 1; y < HEIGHT; ++y)
            {
                const int row = tall && y < 2 ? y : y - 1;

                for (int column = 0; column < LETTER_WIDTH; ++column)
                {
                    if (rows & (1u << (row * LETTER_WIDTH + LETTER_WIDTH - 1 - column)))
                        result.pixels[y * STRIDE + (x + column) / 8] |= 1u << ((x + column) % 8);
                }
            }
        }

        return result;
    }

private:
    static constexpr uint32_t glyph(char letter)
    {
        // Each cell holds five hand-drawn rows, packed from top to bottom
        switch (letter)
        {
        case 'A': return 0x118fe2e;
        case 'B': return 0x1e8fa3e;
        case 'C': return 0xf8420f;
        case 'D': return 0x1e8c63e;
        case 'E': return 0x1f87a1f;
        case 'F': return 0x1087a1f;
        case 'G': return 0xf8ce0f;
        case 'H': return 0x118fe31;
        case 'I': return 0x1f2109f;
        case 'J': return 0xe88421;
        case 'K': return 0x1197251;
        case 'L': return 0x1f84210;
        case 'M': return 0x118d771;
        case 'N': return 0x119d731;
        case 'O': return 0xe8c62e;
        case 'P': return 0x1087a3e;
        case 'Q': return 0xbac62e;
        case 'R': return 0x1197a3e;
        case 'S': return 0x1e0ba0f;
        case 'T': return 0x42109f;
        case 'U': return 0xe8c631;
        case 'V': return 0x454631;
        case 'W': return 0x11dd631;
        case 'X': return 0x1151151;
        case 'Y': return 0x421151;
        case 'Z': return 0x1f4105f;
        case '0': return 0xe8d62e;
        case '1': return 0xe21184;
        case '2': return 0x1f20a2e;
        case '3': return 0x1e0983e;
        case '4': return 0x217e52;
        case '5': return 0x1e0fa1f;
        case '6': return 0xe8fa0e;
        case '7': return 0x84105f;
        case '8': return 0xe8ba2e;
        case '9': return 0xe0be2e;

        case ' ': return 0;
        case '-': return 0x7c00;
        case '.': return 0x400000;
        default: return 0x40222e;
        }
    }
};
