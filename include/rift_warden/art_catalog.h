#ifndef RIFT_WARDEN_ART_CATALOG_H
#define RIFT_WARDEN_ART_CATALOG_H
#include <stddef.h>
#include <stdint.h>
#include "hyr/hyr.h"
#include "hyr/hyr_render_plus.h"
#ifdef __cplusplus
extern "C" {
#endif
#define RW_ART_CONCEPT_COUNT 15u
#define RW_ART_RUNTIME_IMAGE_COUNT 16u
typedef enum RwArtImageId {
    RW_ART_MAIN_MENU_KEYART=0, RW_ART_LAST_HEARTH, RW_ART_BELLFOUNDRY,
    RW_ART_ASH_ORCHARD, RW_ART_DROWNED_GALLERY, RW_ART_TOLLKEEPERS_CAUSEWAY,
    RW_ART_OATHBOUND_DUELIST, RW_ART_FORGE_COMPANION, RW_ART_WITCH_CHRONICLER,
    RW_ART_HOODED_CARTOGRAPHER, RW_ART_HEARTH_CREST_MESSENGER,
    RW_ART_KNOTTED_VOWS_CHAPEL, RW_ART_CROWNLESS_COURT, RW_ART_LAST_GATE,
    RW_ART_RIFT_WARDEN, RW_ART_DAWN_AFTER_RIFT
} RwArtImageId;
typedef enum RwArtStatus {
    RW_ART_OK=0, RW_ART_INVALID_ARGUMENT, RW_ART_IO_ERROR, RW_ART_BAD_BMP,
    RW_ART_UNSUPPORTED_BMP, RW_ART_BUFFER_TOO_SMALL, RW_ART_OUT_OF_MEMORY,
    RW_ART_INCOMPLETE_CATALOG
} RwArtStatus;
typedef struct RwArtImage {
    uint32_t *pixels;
    size_t pixel_bytes;
    HyrRenderTexture texture;
} RwArtImage;
typedef struct RwArtCatalog {
    RwArtImage images[RW_ART_RUNTIME_IMAGE_COUNT];
    uint32_t loaded_mask;
} RwArtCatalog;
/* Catalog must be zero-initialized before the first load. */
RwArtStatus rw_art_bmp_decode_argb8888(const uint8_t *encoded,size_t encoded_bytes,
    uint32_t *output_pixels,size_t output_capacity_bytes,HyrImageInfo *out_info);
RwArtStatus rw_art_catalog_load(RwArtCatalog *catalog,const char *asset_directory);
void rw_art_catalog_destroy(RwArtCatalog *catalog);
int rw_art_catalog_is_complete(const RwArtCatalog *catalog);
const HyrRenderTexture *rw_art_catalog_texture(const RwArtCatalog *catalog,RwArtImageId image);
const char *rw_art_status_name(RwArtStatus status);
#ifdef __cplusplus
}
#endif
#endif
