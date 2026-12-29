#include "Enlarge.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define REACH      2 // Pixels to each side that are mixed
#define SPAN       ((REACH * 2) + 1)
#define SAMPLES    (SPAN * SPAN)
#define PARTS      4     // Of each pixel
#define QUARTER    0.25F // Between the center of a pixel and those of its parts
#define WIDE       0.62F // How far pixels are mixed where there is no line
#define ALONG      1.25F // And next to a line, in both directions
#define ACROSS     0.40F
#define ANGLES     32
#define STRENGTHS  8     // From no line to a clear one
#define UNIT       4096  // Sum of all weights
#define FLAT_NOISE 70.0F // Changes of brightness that are no line yet
#define EDGE_LOW   0.30F // Where the outline of soft images begins and ends
#define EDGE_HIGH  0.70F
#define HALF_TURN  3.14159265F

typedef struct Picture {
    const uint32_t *pixels;
    float          *light; // Brightness of all pixels, those that are transparent have that of their neighbors
    int             width;
    int             height;
} Picture;

// The same few shapes are used again and again: how much of each pixel goes into the parts of the one in the middle
static int16_t kernels[STRENGTHS][ANGLES][PARTS][SAMPLES];
static bool    has_kernels;

static void Enlarge__CreateKernel(int16_t *result, float strong, float angle, float part_x, float part_y) {
    const float across_x = cosf(angle);
    const float across_y = sinf(angle);
    const float along    = WIDE + ((ALONG - WIDE) * strong);
    const float across   = WIDE + ((ACROSS - WIDE) * strong);
    float       weights[SAMPLES];
    float       total = 0;
    for (int i = 0; i < SAMPLES; i++) {
        const float way_x  = (float)((i % SPAN) - REACH) - part_x;
        const float way_y  = (float)((i / SPAN) - REACH) - part_y;
        const float u      = ((way_x * across_x) + (way_y * across_y)) / across;
        const float v      = ((way_y * across_x) - (way_x * across_y)) / along;
        weights[i]         = expf(-((u * u) + (v * v)) / 2);
        total             += weights[i];
    }
    int rest = UNIT;
    for (int i = 0; i < SAMPLES; i++) {
        result[i]  = (int16_t)(weights[i] * UNIT / total);
        rest      -= result[i];
    }
    result[SAMPLES / 2] = (int16_t)(result[SAMPLES / 2] + rest);
}

static void Enlarge__CreateKernels(void) {
    for (int i = 0; i < STRENGTHS * ANGLES * PARTS; i++) {
        const int part     = i % PARTS;
        const int angle    = i / PARTS % ANGLES;
        const int strength = i / PARTS / ANGLES;
        Enlarge__CreateKernel(kernels[strength][angle][part], (float)strength / (STRENGTHS - 1),
                              (float)angle * HALF_TURN / ANGLES, part % 2 == 0 ? -QUARTER : QUARTER,
                              part / 2 == 0 ? -QUARTER : QUARTER);
    }
    has_kernels = true;
}

static int Enlarge__Clamp(int value, int max) { return value < 0 ? 0 : (value > max ? max : value); }

static float Enlarge__GetLight(const Picture *picture, int x, int y) {
    x = Enlarge__Clamp(x, picture->width - 1);
    y = Enlarge__Clamp(y, picture->height - 1);
    return picture->light[((size_t)y * (size_t)picture->width) + (size_t)x];
}

static float Enlarge__Measure(uint32_t pixel) {
    return (0.3F * (float)(pixel >> 24)) + (0.59F * (float)((pixel >> 16) & 0xFF)) +
           (0.11F * (float)((pixel >> 8) & 0xFF));
}

// An outline must not look like a line inside of the image, so transparent pixels get the brightness next to them
static void Enlarge__FillLight(const Picture *picture) {
    for (int y = 0; y < picture->height; y++) {
        for (int x = 0; x < picture->width; x++) {
            const size_t index = ((size_t)y * (size_t)picture->width) + (size_t)x;
            float        sum   = 0;
            int          count = 0;
            for (int i = 0; (picture->pixels[index] & 0xFF) == 0 && i < 9; i++) {
                const int near_x = x + (i % 3) - 1;
                const int near_y = y + (i / 3) - 1;
                if (near_x >= 0 && near_y >= 0 && near_x < picture->width && near_y < picture->height) {
                    const uint32_t pixel = picture->pixels[((size_t)near_y * (size_t)picture->width) + (size_t)near_x];
                    if ((pixel & 0xFF) != 0) {
                        sum += Enlarge__Measure(pixel);
                        count++;
                    }
                }
            }
            picture->light[index] = count > 0 ? sum / (float)count : Enlarge__Measure(picture->pixels[index]);
        }
    }
}

// Returns the weights for all parts of a pixel
static const int16_t (*Enlarge__FindKernel(const Picture *picture, int x, int y)) [SAMPLES] {
    float xx = 0;
    float xy = 0;
    float yy = 0;
    for (int i = 0; i < 9; i++) {
        const int   at_x    = x + (i % 3) - 1;
        const int   at_y    = y + (i / 3) - 1;
        const float weight  = (i % 2 == 0 ? 1.0F : 2.0F) + (i == 4 ? 3.0F : 0.0F);
        const float right   = Enlarge__GetLight(picture, at_x + 1, at_y) - Enlarge__GetLight(picture, at_x - 1, at_y);
        const float down    = Enlarge__GetLight(picture, at_x, at_y + 1) - Enlarge__GetLight(picture, at_x, at_y - 1);
        xx                 += weight * right * right;
        xy                 += weight * right * down;
        yy                 += weight * down * down;
    }
    const float root     = sqrtf(((xx - yy) * (xx - yy)) + (4 * xy * xy));
    const int   strength = (int)(root / (xx + yy + (FLAT_NOISE * FLAT_NOISE)) * (STRENGTHS - 1) + 0.5F);
    if (strength == 0) {
        return (const int16_t (*)[SAMPLES])kernels[0][0];
    }
    // The change of brightness is largest across the line
    const float angle = 0.5F * atan2f(2 * xy, xx - yy);
    const int   turn  = (int)lroundf(angle * ANGLES / HALF_TURN);
    return (const int16_t (*)[SAMPLES])kernels[strength][(turn + ANGLES) % ANGLES];
}

static uint32_t Enlarge__MixHard(const uint32_t samples[SAMPLES], const int16_t *weights) {
    const uint32_t own   = samples[SAMPLES / 2];
    int            red   = UNIT / 2;
    int            green = UNIT / 2;
    int            blue  = UNIT / 2;
    for (int i = 0; i < SAMPLES; i++) {
        const uint32_t pixel  = samples[i];
        red                  += weights[i] * (int)(pixel >> 24);
        green                += weights[i] * (int)((pixel >> 16) & 0xFF);
        blue                 += weights[i] * (int)((pixel >> 8) & 0xFF);
    }
    return ((uint32_t)(red / UNIT) << 24) | ((uint32_t)(green / UNIT) << 16) | ((uint32_t)(blue / UNIT) << 8) |
           (own & 0xFF);
}

static uint32_t Enlarge__MixSoft(const uint32_t samples[SAMPLES], const int16_t *weights) {
    int red   = 0;
    int green = 0;
    int blue  = 0;
    int solid = 0;
    for (int i = 0; i < SAMPLES; i++) {
        const uint32_t pixel   = samples[i];
        const int      amount  = weights[i] * (int)(pixel & 0xFF) / 255;
        solid                 += amount;
        red                   += amount * (int)(pixel >> 24);
        green                 += amount * (int)((pixel >> 16) & 0xFF);
        blue                  += amount * (int)((pixel >> 8) & 0xFF);
    }
    const float alpha = (((float)solid / UNIT) - EDGE_LOW) / (EDGE_HIGH - EDGE_LOW);
    if (alpha <= 0) {
        return 0;
    }
    const int half = solid / 2;
    return ((uint32_t)((red + half) / solid) << 24) | ((uint32_t)((green + half) / solid) << 16) |
           ((uint32_t)((blue + half) / solid) << 8) | (alpha >= 1 ? 0xFFU : (uint32_t)((alpha * 255) + 0.5F));
}

// Returns false if everything around is transparent
static bool Enlarge__Collect(const Picture *picture, int x, int y, uint32_t samples[SAMPLES]) {
    uint32_t any = 0;
    for (int i = 0; i < SAMPLES; i++) {
        const int at_x  = x + (i % SPAN) - REACH;
        const int at_y  = y + (i / SPAN) - REACH;
        samples[i]      = at_x < 0 || at_y < 0 || at_x >= picture->width || at_y >= picture->height
                              ? 0
                              : picture->pixels[((size_t)at_y * (size_t)picture->width) + (size_t)at_x];
        any            |= samples[i] & 0xFF;
    }
    return any != 0;
}

static uint32_t Enlarge__FindSubstitute(const uint32_t samples[SAMPLES], int index) {
    int x = (index % SPAN) - REACH;
    int y = (index / SPAN) - REACH;
    while (x != 0 || y != 0) {
        const int      next_x = x - (x > 0) + (x < 0);
        const int      next_y = y - (y > 0) + (y < 0);
        const uint32_t beside = samples[((y + REACH) * SPAN) + next_x + REACH];
        const uint32_t above  = samples[((next_y + REACH) * SPAN) + x + REACH];
        if (x != 0 && (beside & 0xFF) != 0) {
            return beside;
        }
        if (y != 0 && (above & 0xFF) != 0) {
            return above;
        }
        x = next_x;
        y = next_y;
    }
    return samples[SAMPLES / 2];
}

// The closest pixels stand in for those that are missing, so edges get as smooth as the rest and neighboring images
// still fit
static bool Enlarge__Complete(uint32_t samples[SAMPLES]) {
    uint32_t complete[SAMPLES];
    bool     missing = false;
    for (int i = 0; i < SAMPLES; i++) {
        const bool empty  = (samples[i] & 0xFF) == 0;
        complete[i]       = empty ? Enlarge__FindSubstitute(samples, i) : samples[i];
        missing          |= empty;
    }
    memcpy(samples, complete, sizeof(complete));
    return missing;
}

static bool Enlarge__IsSolid(const Picture *picture, int x, int y) {
    x = Enlarge__Clamp(x, picture->width - 1);
    y = Enlarge__Clamp(y, picture->height - 1);
    return (picture->pixels[((size_t)y * (size_t)picture->width) + (size_t)x] & 0xFF) != 0;
}

// Cuts and fills the corners of steps in a hard outline. The same corner that one image loses is won by the one that
// begins behind the line, so there are no gaps between them.
static bool Enlarge__IsPartSolid(const Picture *picture, int x, int y, int part) {
    const int  dx     = part % 2 == 0 ? -1 : 1;
    const int  dy     = part / 2 == 0 ? -1 : 1;
    const bool own    = Enlarge__IsSolid(picture, x, y);
    const bool corner = Enlarge__IsSolid(picture, x + dx, y) != own && Enlarge__IsSolid(picture, x, y + dy) != own &&
                        Enlarge__IsSolid(picture, x - dx, y) == own && Enlarge__IsSolid(picture, x, y - dy) == own;
    return own != corner;
}

static void Enlarge__DoubleHard(const Picture *picture, int x, int y, uint32_t samples[SAMPLES], uint32_t *result) {
    bool solid[PARTS];
    bool any = false;
    for (int i = 0; i < PARTS; i++) {
        solid[i]  = Enlarge__IsPartSolid(picture, x, y, i);
        any      |= solid[i];
    }
    if (any) {
        // A corner that is filled has the color of its neighbors
        for (int i = 0; (samples[SAMPLES / 2] & 0xFF) == 0 && i < SAMPLES; i++) {
            const int away = abs((i % SPAN) - REACH) + abs((i / SPAN) - REACH);
            if (away == 1 && (samples[i] & 0xFF) != 0) {
                samples[SAMPLES / 2] = samples[i];
            }
        }
        // The direction of a line is not known if a part of it is missing
        const bool missing = Enlarge__Complete(samples);
        const int16_t (*weights)[SAMPLES] =
            missing ? (const int16_t (*)[SAMPLES])kernels[0][0] : Enlarge__FindKernel(picture, x, y);
        for (int i = 0; i < PARTS; i++) {
            const uint32_t color                           = solid[i] ? Enlarge__MixHard(samples, weights[i]) : 0;
            result[(i / 2 * picture->width * 2) + (i % 2)] = color;
        }
        return;
    }
    result[0] = result[1] = result[picture->width * 2] = result[(picture->width * 2) + 1] = 0;
}

bool Enlarge_Double(const uint32_t *source, int width, int height, bool soft_edges, uint32_t *result) {
    const size_t  count   = (size_t)width * (size_t)height;
    const Picture picture = {source, malloc((count + 1) * sizeof(float)), width, height};
    if (picture.light == NULL) {
        return false;
    }
    if (!has_kernels) {
        Enlarge__CreateKernels();
    }
    Enlarge__FillLight(&picture);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            uint32_t        samples[SAMPLES];
            uint32_t *const first = &result[(((size_t)y * (size_t)width * 2) + (size_t)x) * 2];
            const bool      any   = Enlarge__Collect(&picture, x, y, samples);
            if (!any) {
                first[0] = first[1] = first[width * 2] = first[(width * 2) + 1] = 0;
            } else if (soft_edges) {
                const int16_t (*weights)[SAMPLES] = Enlarge__FindKernel(&picture, x, y);
                for (int i = 0; i < PARTS; i++) {
                    first[(i / 2 * width * 2) + (i % 2)] = Enlarge__MixSoft(samples, weights[i]);
                }
            } else {
                Enlarge__DoubleHard(&picture, x, y, samples, first);
            }
        }
    }
    free(picture.light);
    return true;
}
