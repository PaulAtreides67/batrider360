/* batrider360 test 34 (user): JPEG decode for the website viewer (stb_image, as ibara360 webdat.c). */
#include <stdlib.h>

#include "webjpeg.h"

#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_ASSERT(x) ((void)(x))
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int webjpeg_argb(const void *jpg, uint32_t n, uint32_t *out, int w, int h)
{
	unsigned char *px;
	int x = 0, y = 0, comp = 0;
	uint32_t i, count;

	if (!jpg || !n || !out || w <= 0 || h <= 0 || n > 0x7FFFFFFFu)
		return 0;
	px = stbi_load_from_memory((const stbi_uc *)jpg, (int)n, &x, &y, &comp, 4);
	if (!px)
		return 0;
	if (x != w || y != h) {
		stbi_image_free(px);
		return 0;
	}
	count = (uint32_t)w * (uint32_t)h;
	for (i = 0; i < count; i++) {
		const unsigned char *p = px + (size_t)i * 4;
		out[i] = 0xFF000000u | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
	}
	stbi_image_free(px);
	return 1;
}
