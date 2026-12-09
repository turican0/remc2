#include "BitmapIO.h"

#include <cstdio>
#include <string>
#include <vector>

// the PNG writer of the main project (header only, remc2/lib)
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../../remc2/lib/stb_image_write.h"

namespace
{
	void PutLe16(std::vector<uint8_t>& out, size_t pos, uint32_t value)
	{
		out[pos] = uint8_t(value);
		out[pos + 1] = uint8_t(value >> 8);
	}

	void PutLe32(std::vector<uint8_t>& out, size_t pos, uint32_t value)
	{
		PutLe16(out, pos, value);
		PutLe16(out, pos + 2, value >> 16);
	}
}

uint8_t BitmapIO::MultiplyValue(uint8_t value, double multiplier)
{
	int result = int(value * multiplier);
	return uint8_t(result < 0 ? 0 : result > 255 ? 255 : result);
}

void BitmapIO::WritePosistructToPng(const uint8_t* palette, const uint8_t* pixels, int width, int height, const char* filename,
	int padding, double multiplier)
{
	WritePosistructToPng(palette, pixels, width, height, filename, padding, multiplier, 0, 255, 0);
}

void BitmapIO::WritePosistructToPng(const uint8_t* palette, const uint8_t* pixels, int width, int height, const char* filename,
	int padding, double multiplier, uint8_t transparentR, uint8_t transparentG, uint8_t transparentB)
{
	const int outWidth = width + 2 * padding;
	const int outHeight = height + 2 * padding;
	std::vector<uint8_t> rgba(size_t(outWidth) * outHeight * 4);

	auto setTransparent = [&](uint8_t* out) {
		out[0] = transparentR;
		out[1] = transparentG;
		out[2] = transparentB;
		out[3] = 0;
	};
	auto setColour = [&](uint8_t* out, uint8_t colour) {
		out[0] = MultiplyValue(palette[colour * 3], multiplier);
		out[1] = MultiplyValue(palette[colour * 3 + 1], multiplier);
		out[2] = MultiplyValue(palette[colour * 3 + 2], multiplier);
		out[3] = 255;
	};

	for (int y = 0; y < outHeight; y++)
	{
		for (int x = 0; x < outWidth; x++)
		{
			uint8_t* out = &rgba[(size_t(y) * outWidth + x) * 4];
			const int px = x - padding;
			const int py = y - padding;
			if (px < 0 || py < 0 || px >= width || py >= height)
			{
				setTransparent(out);
				continue;
			}
			const uint8_t colour = pixels[py * width + px];
			setColour(out, colour);
			if (colour != TRANSPARENT_COLOUR)
				continue;

			bool hasNeighbour = false;
			const int neighbours[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } }; // up, down, left, right
			for (const auto& offset : neighbours)
			{
				const int nx = px + offset[0];
				const int ny = py + offset[1];
				if (nx < 0 || ny < 0 || nx >= width || ny >= height)
					continue;
				const uint8_t neighbour = pixels[ny * width + nx];
				if (neighbour != TRANSPARENT_COLOUR)
				{
					setColour(out, neighbour);
					hasNeighbour = true;
				}
			}
			if (!hasNeighbour)
				setTransparent(out);
		}
	}
	WriteImagePNG((std::string(filename) + ".png").c_str(), outWidth, outHeight, rgba.data());
}

void BitmapIO::WritePosistructToAlphaPng(const uint8_t* pixels, int width, int height, const char* filename, int padding)
{
	const int outWidth = width + 2 * padding;
	const int outHeight = height + 2 * padding;
	std::vector<uint8_t> rgba(size_t(outWidth) * outHeight * 4, 255);
	for (int py = 0; py < height; py++)
	{
		for (int px = 0; px < width; px++)
		{
			if (pixels[py * width + px] != TRANSPARENT_COLOUR)
				continue;
			uint8_t* out = &rgba[(size_t(py + padding) * outWidth + px + padding) * 4];
			out[0] = out[1] = out[2] = 0;
		}
	}
	WriteImagePNG((std::string(filename) + "-alpha.png").c_str(), outWidth, outHeight, rgba.data());
}

void BitmapIO::WriteRGBAImageBufferAsImageBMP(const char* path, int width, int height, const uint8_t* palette,
	const uint8_t* pixels, double multiplier)
{
	const int headerSize = 14 + 40;
	const size_t rowSize = size_t(width) * 4; // 32 bit rows need no padding
	std::vector<uint8_t> file(headerSize + rowSize * height, 0);

	file[0] = 'B';
	file[1] = 'M';
	PutLe32(file, 2, uint32_t(file.size()));
	PutLe32(file, 10, headerSize);
	PutLe32(file, 14, 40);
	PutLe32(file, 18, width);
	PutLe32(file, 22, height);
	PutLe16(file, 26, 1);
	PutLe16(file, 28, 32);

	for (int y = 0; y < height; y++)
	{
		uint8_t* row = &file[headerSize + rowSize * (height - 1 - y)]; // bottom up
		for (int x = 0; x < width; x++)
		{
			const uint8_t colour = pixels[y * width + x];
			row[x * 4 + 0] = MultiplyValue(palette[colour * 3 + 2], multiplier);
			row[x * 4 + 1] = MultiplyValue(palette[colour * 3 + 1], multiplier);
			row[x * 4 + 2] = MultiplyValue(palette[colour * 3], multiplier);
			row[x * 4 + 3] = colour != 255 ? 255 : 0;
		}
	}

	FILE* out = fopen(path, "wb");
	if (!out)
	{
		fprintf(stderr, "Could not open file %s for writing\n", path);
		return;
	}
	fwrite(file.data(), file.size(), 1, out);
	fclose(out);
}

bool BitmapIO::WriteImagePNG(const char* filename, int width, int height, const uint8_t* rgba)
{
	if (!stbi_write_png(filename, width, height, 4, rgba, width * 4))
	{
		fprintf(stderr, "Could not write %s\n", filename);
		return false;
	}
	return true;
}
