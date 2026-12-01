#pragma once

// Writes palette pictures (one byte per pixel, VGA palette of 768 bytes, 0..63) as PNG or BMP; PNG through
// stb_image_write of the main project (remc2/lib). Colour 0 is transparent.

#include <cstdint>

class BitmapIO
{
public:
	static const int TRANSPARENT_COLOUR = 0;

	// RGBA PNG <filename>.png. A transparent pixel next to an opaque one takes its colour (up, down, left, right;
	// the last found wins) and stays opaque, so scaling the picture does not darken its edges; the other
	// transparent pixels are the transparent colour (green by default) with alpha 0.
	static void WritePosistructToPng(const uint8_t* palette, const uint8_t* pixels, int width, int height, const char* filename,
		int padding = 0, double multiplier = 4);
	static void WritePosistructToPng(const uint8_t* palette, const uint8_t* pixels, int width, int height, const char* filename,
		int padding, double multiplier, uint8_t transparentR, uint8_t transparentG, uint8_t transparentB);

	// the mask <filename>-alpha.png: black where transparent, white elsewhere (and in the padding)
	static void WritePosistructToAlphaPng(const uint8_t* pixels, int width, int height, const char* filename,
		int padding);

	// 32 bit BMP; colour 255 gets alpha 0
	static void WriteRGBAImageBufferAsImageBMP(const char* path, int width, int height, const uint8_t* palette,
		const uint8_t* pixels, double multiplier = 4);

private:
	static bool WriteImagePNG(const char* filename, int width, int height, const uint8_t* rgba);
	static uint8_t MultiplyValue(uint8_t value, double multiplier);
};
