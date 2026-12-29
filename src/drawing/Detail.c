#include "Detail.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../util/Blur.h"
#include "../util/Enlarge.h"
#include <stdlib.h>

int Detail_GetScale(void) { return AbyssConfiguration_GetFineTextures() ? 2 : 1; }

SDL_Texture *Detail_CreateTexture(uint32_t *pixels, int width, int height, bool soft_edges) {
    const int scale = Detail_GetScale();
    uint32_t *fine  = NULL;
    if (scale > 1) {
        fine = malloc((size_t)width * (size_t)height * (size_t)(scale * scale) * sizeof(uint32_t));
        FAIL_IF_NULL(fine);
        if (!Enlarge_Double(pixels, width, height, soft_edges, fine)) {
            LOG_FATAL("Failed to allocate memory.");
        }
    } else {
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
