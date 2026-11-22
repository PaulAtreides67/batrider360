/* batrider360 test 34 (user): JPEG -> 0xFFRRGGBB for the website viewer. */
#ifndef BR_WEBJPEG_H
#define BR_WEBJPEG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Decode a JPEG into out as 0xFFRRGGBB. Returns 1 only when it decodes to exactly w x h. */
int webjpeg_argb(const void *jpg, uint32_t n, uint32_t *out, int w, int h);

#ifdef __cplusplus
}
#endif

#endif
