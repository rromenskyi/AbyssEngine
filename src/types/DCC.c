#include "DCC.h"
#include <stdlib.h>
#include <string.h>

#define SIGNATURE          0x74
#define HEADER_SIZE        15
#define MAX_FRAMES         256
#define MAX_DIMENSION      1024
#define CELL_SIZE          4
#define FLAG_RAW_PIXELS    1
#define FLAG_EQUAL_CELLS   2
#define MAX_DISPLACEMENT   15
#define COLORS_PER_CELL    4
#define PALETTE_SIZE       256
#define STREAM_LENGTH_BITS 20
#define FRAME_FIELD_COUNT  7
#define FRAME_FIELD_WIDTH  1
#define FRAME_FIELD_HEIGHT 2
#define FRAME_FIELD_X      3
#define FRAME_FIELD_Y      4
#define FRAME_FIELD_EXTRA  5

typedef struct BitStream {
    const uint8_t *data;
    size_t         position; // In bits
    size_t         end;
    bool           failed;
} BitStream;

// A cell of the direction, the cells of all frames are aligned to these
typedef struct BufferCell {
    bool    used;
    uint8_t colors[COLORS_PER_CELL];
    int     last_x;
    int     last_y;
    int     last_width; // Zero if nothing was drawn yet
    int     last_height;
} BufferCell;

typedef struct FrameCell {
    int     x; // Relative to the direction
    int     y;
    int     width;
    int     height;
    int     buffer_index;
    bool    equal; // Same image as in the previous frame
    uint8_t colors[COLORS_PER_CELL];
} FrameCell;

typedef struct Decoder {
    BitStream   equal_cells;
    BitStream   pixel_masks;
    BitStream   encoding_types;
    BitStream   raw_pixels;
    BitStream   pixel_codes;
    int         left; // Bounds of all frames
    int         top;
    int         width;
    int         height;
    int         columns;
    uint8_t     palette[PALETTE_SIZE];
    BufferCell *buffer;
    uint8_t    *bitmap;
    FrameCell  *cells[MAX_FRAMES];
    size_t      cell_counts[MAX_FRAMES];
} Decoder;

static uint32_t DCC__ReadU32(const uint8_t *data) {
    return (uint32_t)data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

static uint32_t DCC__ReadBits(BitStream *stream, uint32_t count) {
    if (count > stream->end - stream->position) {
        stream->failed   = true;
        stream->position = stream->end;
        return 0;
    }
    uint32_t result = 0;
    for (uint32_t i = 0; i < count; i++, stream->position++) {
        result |= (uint32_t)((stream->data[stream->position / 8] >> (stream->position % 8)) & 1) << i;
    }
    return result;
}

static int32_t DCC__SignExtend(uint32_t value, uint32_t bits) {
    if (bits > 0 && bits < 32 && (value >> (bits - 1)) != 0) {
        value |= UINT32_MAX << bits;
    }
    return (int32_t)value;
}

// Takes the given number of bits off the front of a stream
static BitStream DCC__SplitStream(BitStream *stream, uint32_t length) {
    BitStream result = *stream;
    if (length > stream->end - stream->position) {
        stream->failed = true;
        length         = 0;
    }
    result.end        = stream->position + length;
    stream->position += length;
    return result;
}

static bool DCC__ReadFrameHeaders(BitStream *stream, DCCDirection *direction, uint32_t *flags) {
    static const uint8_t field_sizes[] = {0, 1, 2, 4, 6, 8, 10, 12, 14, 16, 20, 24, 26, 28, 30, 32};

    DCC__ReadBits(stream, 32); // Size of the decoded data
    *flags = DCC__ReadBits(stream, 2);
    uint32_t sizes[FRAME_FIELD_COUNT];
    for (int i = 0; i < FRAME_FIELD_COUNT; i++) {
        sizes[i] = field_sizes[DCC__ReadBits(stream, 4)];
    }

    size_t extra_bytes = 0;
    for (uint32_t i = 0; i < direction->frame_count; i++) {
        uint32_t values[FRAME_FIELD_COUNT];
        for (int field = 0; field < FRAME_FIELD_COUNT; field++) {
            values[field] = DCC__ReadBits(stream, sizes[field]);
        }
        const bool    bottom_up = DCC__ReadBits(stream, 1) != 0;
        const int32_t x         = DCC__SignExtend(values[FRAME_FIELD_X], sizes[FRAME_FIELD_X]);
        const int32_t y         = DCC__SignExtend(values[FRAME_FIELD_Y], sizes[FRAME_FIELD_Y]);
        if (stream->failed || values[FRAME_FIELD_WIDTH] == 0 || values[FRAME_FIELD_WIDTH] > MAX_DIMENSION ||
            values[FRAME_FIELD_HEIGHT] == 0 || values[FRAME_FIELD_HEIGHT] > MAX_DIMENSION || x < -MAX_DIMENSION ||
            x > MAX_DIMENSION || y < -MAX_DIMENSION || y > MAX_DIMENSION) {
            return false;
        }

        DCCFrame *frame  = &direction->frames[i];
        frame->width     = (int32_t)values[FRAME_FIELD_WIDTH];
        frame->height    = (int32_t)values[FRAME_FIELD_HEIGHT];
        frame->left      = x;
        frame->top       = bottom_up ? y : y - frame->height + 1;
        extra_bytes     += values[FRAME_FIELD_EXTRA];
    }

    if (extra_bytes > 0) {
        stream->position = (stream->position + 7) / 8 * 8;
        if (stream->position > stream->end || extra_bytes > (stream->end - stream->position) / 8) {
            return false;
        }
        stream->position += extra_bytes * 8;
    }
    return true;
}

static void DCC__OpenStreams(Decoder *decoder, BitStream *stream, uint32_t flags) {
    uint32_t equal_cells    = 0;
    uint32_t encoding_types = 0;
    uint32_t raw_pixels     = 0;
    if ((flags & FLAG_EQUAL_CELLS) != 0) {
        equal_cells = DCC__ReadBits(stream, STREAM_LENGTH_BITS);
    }
    const uint32_t pixel_masks = DCC__ReadBits(stream, STREAM_LENGTH_BITS);
    if ((flags & FLAG_RAW_PIXELS) != 0) {
        encoding_types = DCC__ReadBits(stream, STREAM_LENGTH_BITS);
        raw_pixels     = DCC__ReadBits(stream, STREAM_LENGTH_BITS);
    }

    int count = 0;
    for (int i = 0; i < PALETTE_SIZE; i++) {
        if (DCC__ReadBits(stream, 1) != 0) {
            decoder->palette[count++] = (uint8_t)i;
        }
    }

    decoder->equal_cells    = DCC__SplitStream(stream, equal_cells);
    decoder->pixel_masks    = DCC__SplitStream(stream, pixel_masks);
    decoder->encoding_types = DCC__SplitStream(stream, encoding_types);
    decoder->raw_pixels     = DCC__SplitStream(stream, raw_pixels);
    decoder->pixel_codes    = *stream;
}

static bool DCC__AllocateBuffers(Decoder *decoder, const DCCDirection *direction) {
    int right     = -MAX_DIMENSION * 2;
    int bottom    = -MAX_DIMENSION * 2;
    decoder->left = MAX_DIMENSION * 2;
    decoder->top  = MAX_DIMENSION * 2;
    for (uint32_t i = 0; i < direction->frame_count; i++) {
        const DCCFrame *frame = &direction->frames[i];
        decoder->left         = frame->left < decoder->left ? frame->left : decoder->left;
        decoder->top          = frame->top < decoder->top ? frame->top : decoder->top;
        right                 = frame->left + frame->width > right ? frame->left + frame->width : right;
        bottom                = frame->top + frame->height > bottom ? frame->top + frame->height : bottom;
    }
    decoder->width   = right - decoder->left;
    decoder->height  = bottom - decoder->top;
    decoder->columns = (decoder->width + CELL_SIZE - 1) / CELL_SIZE;

    const int rows  = (decoder->height + CELL_SIZE - 1) / CELL_SIZE;
    decoder->buffer = calloc((size_t)decoder->columns * (size_t)rows, sizeof(BufferCell));
    decoder->bitmap = calloc((size_t)decoder->width * (size_t)decoder->height, 1);
    return decoder->buffer != NULL && decoder->bitmap != NULL;
}

// Splits a side of a frame into cells: the first one ends at a cell border of the direction and a single pixel left at
// the end is added to the last cell. Returns the number of cells.
static int DCC__SplitSide(int offset, int length, int *first) {
    *first = CELL_SIZE - (offset % CELL_SIZE);
    if (length - *first <= 1) {
        *first = length;
        return 1;
    }
    const int rest = length - *first - 1;
    return 1 + ((rest + CELL_SIZE - 1) / CELL_SIZE);
}

static bool DCC__CreateFrameCells(Decoder *decoder, const DCCFrame *frame, uint32_t frame_index) {
    const int offset_x = frame->left - decoder->left;
    const int offset_y = frame->top - decoder->top;
    int       first_width;
    int       first_height;
    const int columns = DCC__SplitSide(offset_x, frame->width, &first_width);
    const int rows    = DCC__SplitSide(offset_y, frame->height, &first_height);

    FrameCell *cells = calloc((size_t)columns * (size_t)rows, sizeof(FrameCell));
    if (cells == NULL) {
        return false;
    }
    decoder->cells[frame_index]       = cells;
    decoder->cell_counts[frame_index] = (size_t)columns * (size_t)rows;

    for (int row = 0; row < rows; row++) {
        const int y      = row == 0 ? 0 : first_height + ((row - 1) * CELL_SIZE);
        const int next_y = row == rows - 1 ? frame->height : first_height + (row * CELL_SIZE);
        for (int column = 0; column < columns; column++) {
            const int  x       = column == 0 ? 0 : first_width + ((column - 1) * CELL_SIZE);
            const int  next_x  = column == columns - 1 ? frame->width : first_width + (column * CELL_SIZE);
            FrameCell *cell    = &cells[(row * columns) + column];
            cell->x            = offset_x + x;
            cell->y            = offset_y + y;
            cell->width        = next_x - x;
            cell->height       = next_y - y;
            cell->buffer_index = ((cell->y / CELL_SIZE) * decoder->columns) + (cell->x / CELL_SIZE);
        }
    }
    return true;
}

// Reads the colors of a cell. Those not in the mask are taken from the last frame that had this cell.
static void DCC__ReadColors(Decoder *decoder, FrameCell *cell) {
    BufferCell *previous = &decoder->buffer[cell->buffer_index];
    uint32_t    mask     = 0xF;
    if (previous->used) {
        if (decoder->equal_cells.end > 0 && decoder->equal_cells.position < decoder->equal_cells.end) {
            cell->equal = DCC__ReadBits(&decoder->equal_cells, 1) != 0;
        }
        if (cell->equal) {
            return;
        }
        mask = DCC__ReadBits(&decoder->pixel_masks, COLORS_PER_CELL);
    }

    bool raw = false;
    if (mask != 0 && decoder->encoding_types.position < decoder->encoding_types.end) {
        raw = DCC__ReadBits(&decoder->encoding_types, 1) != 0;
    }

    uint8_t  stack[COLORS_PER_CELL];
    int      count = 0;
    uint32_t last  = 0;
    for (uint32_t bits = mask; bits != 0; bits &= bits - 1) {
        uint32_t color = last;
        if (raw) {
            color = DCC__ReadBits(&decoder->raw_pixels, 8);
        } else {
            uint32_t displacement;
            do {
                displacement  = DCC__ReadBits(&decoder->pixel_codes, 4);
                color        += displacement;
            } while (displacement == MAX_DISPLACEMENT);
        }
        if (color == last) {
            break;
        }
        stack[count++] = (uint8_t)color;
        last           = color;
    }

    for (int i = 0; i < COLORS_PER_CELL; i++) {
        if ((mask & (1U << i)) != 0) {
            previous->colors[i] = count > 0 ? stack[--count] : 0;
        }
    }
    previous->used = true;
    memcpy(cell->colors, previous->colors, sizeof(cell->colors));
}

static void DCC__DrawCell(Decoder *decoder, const FrameCell *cell) {
    BufferCell *buffer = &decoder->buffer[cell->buffer_index];
    uint8_t    *dest   = decoder->bitmap + ((size_t)cell->y * (size_t)decoder->width) + cell->x;

    if (cell->equal) {
        const bool     same   = cell->width == buffer->last_width && cell->height == buffer->last_height;
        const uint8_t *source = decoder->bitmap + ((size_t)buffer->last_y * (size_t)decoder->width) + buffer->last_x;
        uint8_t        copy[(CELL_SIZE + 1) * (CELL_SIZE + 1)];
        for (int y = 0; same && y < cell->height; y++) {
            memcpy(copy + (y * cell->width), source + ((size_t)y * (size_t)decoder->width), (size_t)cell->width);
        }
        for (int y = 0; y < cell->height; y++) {
            uint8_t *row = dest + ((size_t)y * (size_t)decoder->width);
            if (same) {
                memcpy(row, copy + (y * cell->width), (size_t)cell->width);
            } else {
                memset(row, 0, (size_t)cell->width);
            }
        }
    } else {
        uint32_t bits = 2;
        if (cell->colors[0] == cell->colors[1]) {
            bits = 0;
        } else if (cell->colors[1] == cell->colors[2]) {
            bits = 1;
        }
        for (int y = 0; y < cell->height; y++) {
            for (int x = 0; x < cell->width; x++) {
                const uint8_t color = cell->colors[DCC__ReadBits(&decoder->pixel_codes, bits)];
                dest[((size_t)y * (size_t)decoder->width) + (size_t)x] = decoder->palette[color];
            }
        }
    }

    buffer->last_x      = cell->x;
    buffer->last_y      = cell->y;
    buffer->last_width  = cell->width;
    buffer->last_height = cell->height;
}

static bool DCC__DecodeFrames(Decoder *decoder, DCCDirection *direction) {
    // The colors of all frames come first in the data, followed by the pixels that use them
    for (uint32_t i = 0; i < direction->frame_count; i++) {
        if (!DCC__CreateFrameCells(decoder, &direction->frames[i], i)) {
            return false;
        }
        for (size_t cell = 0; cell < decoder->cell_counts[i]; cell++) {
            DCC__ReadColors(decoder, &decoder->cells[i][cell]);
        }
    }

    for (uint32_t i = 0; i < direction->frame_count; i++) {
        for (size_t cell = 0; cell < decoder->cell_counts[i]; cell++) {
            DCC__DrawCell(decoder, &decoder->cells[i][cell]);
        }

        DCCFrame *frame = &direction->frames[i];
        frame->pixels   = malloc((size_t)frame->width * (size_t)frame->height);
        if (frame->pixels == NULL) {
            return false;
        }
        for (int y = 0; y < frame->height; y++) {
            const size_t row = (size_t)(frame->top - decoder->top + y) * (size_t)decoder->width;
            memcpy(frame->pixels + ((size_t)y * (size_t)frame->width),
                   decoder->bitmap + row + (frame->left - decoder->left), (size_t)frame->width);
        }
    }

    return !decoder->equal_cells.failed && !decoder->pixel_masks.failed && !decoder->encoding_types.failed &&
           !decoder->raw_pixels.failed && !decoder->pixel_codes.failed;
}

uint32_t DCC_GetDirectionCount(const uint8_t *data, size_t size) {
    return size < HEADER_SIZE || data[0] != SIGNATURE ? 0 : data[2];
}

DCCDirection *DCC_DecodeDirection(const uint8_t *data, size_t size, uint32_t direction) {
    if (size < HEADER_SIZE || data[0] != SIGNATURE) {
        return NULL;
    }
    const uint32_t direction_count = data[2];
    const uint32_t frame_count     = DCC__ReadU32(data + 3);
    if (direction >= direction_count || frame_count == 0 || frame_count > MAX_FRAMES ||
        size < HEADER_SIZE + ((size_t)direction_count * 4)) {
        return NULL;
    }
    const size_t start = DCC__ReadU32(data + HEADER_SIZE + ((size_t)direction * 4));
    const size_t end =
        direction + 1 < direction_count ? DCC__ReadU32(data + HEADER_SIZE + (((size_t)direction + 1) * 4)) : size;
    if (start > end || end > size) {
        return NULL;
    }

    DCCDirection *result  = calloc(1, sizeof(DCCDirection));
    Decoder      *decoder = calloc(1, sizeof(Decoder));
    if (result != NULL) {
        result->frames = calloc(frame_count, sizeof(DCCFrame));
    }

    bool success = false;
    if (result != NULL && result->frames != NULL && decoder != NULL) {
        BitStream stream    = {data + start, 0, (end - start) * 8, false};
        uint32_t  flags     = 0;
        result->frame_count = frame_count;
        if (DCC__ReadFrameHeaders(&stream, result, &flags)) {
            DCC__OpenStreams(decoder, &stream, flags);
            success = !stream.failed && DCC__AllocateBuffers(decoder, result) && DCC__DecodeFrames(decoder, result);
        }
    }

    if (decoder != NULL) {
        for (int i = 0; i < MAX_FRAMES; i++) {
            free(decoder->cells[i]);
        }
        free(decoder->buffer);
        free(decoder->bitmap);
        free(decoder);
    }
    if (!success) {
        DCC_DestroyDirection(&result);
    }
    return result;
}

void DCC_DestroyDirection(DCCDirection **direction) {
    if (*direction == NULL) {
        return;
    }
    for (uint32_t i = 0; i < (*direction)->frame_count; i++) {
        free((*direction)->frames[i].pixels);
    }
    free((*direction)->frames);
    free(*direction);
    *direction = NULL;
}
