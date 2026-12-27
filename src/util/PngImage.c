#include "PngImage.h"
#include <libavcodec/avcodec.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SIDE 8192

static uint8_t *PngImage__CopyPixels(const AVFrame *frame, int *width, int *height) {
    if (frame->format != AV_PIX_FMT_RGBA || frame->width <= 0 || frame->height <= 0 || frame->width > MAX_SIDE ||
        frame->height > MAX_SIDE) {
        return NULL;
    }
    const size_t row    = (size_t)frame->width * 4;
    uint8_t     *result = malloc(row * (size_t)frame->height);
    for (int y = 0; result != NULL && y < frame->height; y++) {
        memcpy(result + ((size_t)y * row), frame->data[0] + ((ptrdiff_t)y * frame->linesize[0]), row);
    }
    *width  = frame->width;
    *height = frame->height;
    return result;
}

uint8_t *PngImage_Decode(const uint8_t *data, size_t size, int *width, int *height) {
    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_PNG);
    if (codec == NULL || data == NULL || size == 0 || size > INT_MAX) {
        return NULL;
    }
    uint8_t        *result  = NULL;
    AVCodecContext *context = avcodec_alloc_context3(codec);
    AVPacket       *packet  = av_packet_alloc();
    AVFrame        *frame   = av_frame_alloc();
    if (context != NULL && packet != NULL && frame != NULL && avcodec_open2(context, codec, NULL) == 0 &&
        av_new_packet(packet, (int)size) == 0) {
        memcpy(packet->data, data, size);
        if (avcodec_send_packet(context, packet) == 0 && avcodec_send_packet(context, NULL) == 0 &&
            avcodec_receive_frame(context, frame) == 0) {
            result = PngImage__CopyPixels(frame, width, height);
        }
    }
    av_frame_free(&frame);
    av_packet_free(&packet);
    avcodec_free_context(&context);
    return result;
}
