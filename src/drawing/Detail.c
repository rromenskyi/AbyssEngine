#include "Detail.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../util/Blur.h"
#include "../util/Enlarge.h"
#include <stdlib.h>

int Detail_GetScale(void) { return AbyssConfiguration_GetFineTextures() ? 2 : 1; }

SDL_Texture *Detail_CreateTexture(uint32_t *pixels, int width, int height, bool soft_edges) {
    return Detail_CreateLargeTexture(pixels, width, height, soft_edges, 1);
}

SDL_Texture *Detail_CreateLargeTexture(uint32_t *pixels, int width, int height, bool soft_edges, int size) {
    const int scale = Detail_GetScale() * size;
    uint32_t *fine  = NULL;
    for (int done = 1; done < scale; done *= 2) {
        const int columns = width * done;
        const int rows    = height * done;
        uint32_t *larger  = malloc((size_t)columns * (size_t)rows * 4 * sizeof(uint32_t));
        if (larger == NULL || !Enlarge_Double(fine == NULL ? pixels : fine, columns, rows, soft_edges, larger)) {
            LOG_FATAL("Failed to allocate memory.");
        }
        free(fine);
        fine = larger;
    }
    if (fine == NULL) {
        // Neighboring images have to fit together, so hard edges stay as they are
        Blur_Apply(pixels, width, height, AbyssConfiguration_GetTextureBlur(), soft_edges);
    }
    SDL_Texture *result = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC,
                                            width * scale, height * scale);
    if (result == NULL) {
        LOG_ERROR("Could not create a texture: %s", SDL_GetError());
    } else {
        SDL_UpdateTexture(result, NULL, fine != NULL ? fine : pixels, width * scale * (int)sizeof(uint32_t));
        SDL_SetTextureBlendMode(result, SDL_BLENDMODE_BLEND);
    }
    free(fine);
    return result;
}
