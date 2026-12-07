// xbrzscale: scales a PNG by xBRZ (2..6x), alpha included.
//   xbrzscale <factor> <in.png> <out.png>
// Build (x64 Native Tools prompt, in this folder): cl /O2 /EHsc /std:c++17 /Fo:bin\ /Fe:bin\xbrzscale.exe xbrzscale.cpp xbrz.cpp
// PNG through stb_image / stb_image_write of the main project (remc2/lib).

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "xbrz.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../../remc2/lib/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../remc2/lib/stb_image_write.h"

int main(int argc, char** argv)
{
	if (argc != 4)
	{
		printf("xbrzscale <factor 2-6> <in.png> <out.png>\n");
		return 1;
	}
	const int factor = atoi(argv[1]);
	if (factor < 2 || factor > xbrz::SCALE_FACTOR_MAX)
	{
		printf("factor 2-%d\n", xbrz::SCALE_FACTOR_MAX);
		return 1;
	}
	int width, height, channels;
	unsigned char* rgba = stbi_load(argv[2], &width, &height, &channels, 4);
	if (!rgba)
	{
		printf("%s not read\n", argv[2]);
		return 2;
	}

	// RGBA bytes to ARGB words (xBRZ: alpha in the high byte)
	std::vector<uint32_t> source(size_t(width) * height);
	for (size_t i = 0; i < source.size(); i++)
	{
		const unsigned char* p = rgba + i * 4;
		source[i] = (uint32_t(p[3]) << 24) | (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
	}
	stbi_image_free(rgba);

	std::vector<uint32_t> target(source.size() * factor * factor);
	xbrz::scale(factor, source.data(), target.data(), width, height, xbrz::ColorFormat::ARGB);

	std::vector<unsigned char> out(target.size() * 4);
	for (size_t i = 0; i < target.size(); i++)
	{
		out[i * 4 + 0] = uint8_t(target[i] >> 16);
		out[i * 4 + 1] = uint8_t(target[i] >> 8);
		out[i * 4 + 2] = uint8_t(target[i]);
		out[i * 4 + 3] = uint8_t(target[i] >> 24);
	}
	if (!stbi_write_png(argv[3], width * factor, height * factor, 4, out.data(), width * factor * 4))
	{
		printf("%s not written\n", argv[3]);
		return 3;
	}
	return 0;
}
