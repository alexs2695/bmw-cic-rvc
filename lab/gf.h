/* QNX 6.3.2 SH-4, as used in the emulator's m3cl layer test. The SDK
 * lacks GF headers. Link against a stub and verify against the kit's libgf. */
#ifndef E91_GF_H
#define E91_GF_H
#include <stdint.h>
typedef struct {
    uint32_t sid, width, height, format, stride;
    uint8_t *addr;
    uint32_t phys_lo, phys_hi, other[24];
} Surface;
extern int gf_dev_attach(void **, const char *, void *);
extern int gf_dev_select_zone(void *, int);
extern int gf_display_attach(void **, void *, unsigned, void *);
extern int gf_layer_attach(void **, void *, unsigned, unsigned);
extern int gf_surface_create_layer(void **, void **, int, int, int, int, unsigned, void *, unsigned);
extern void gf_surface_get_info(void *, Surface *);
extern void gf_layer_set_surfaces(void *, void **, unsigned);
extern void gf_layer_set_src_viewport(void *, int, int, int, int);
extern void gf_layer_set_dst_viewport(void *, int, int, int, int);
extern void gf_layer_set_blending(void *, const void *);
extern void gf_layer_enable(void *);
extern void gf_layer_disable(void *);
extern int gf_layer_update(void *, unsigned);
#endif
