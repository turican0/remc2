// convertpal: an upscaled picture (RGBA PNG) back into the game palette, as the MC2 enhanced graphics were made
// (block128 / bl128*), with the two directional error diffusion and the colour choice of the original tool.
// The paths and the variants (before #define level1 / level2 / level25 / level4 / PalToPNG) are parameters now.
//
//   convertpal --palette <pal> --source <indices> --size <W>x<H> --upscaled <png> --out <indices>
//              [--colors tile|ranges|from12|all] [--water-last 11] [--transparent 0|none] [--no-dither]
//              [--preview <png>]
//   convertpal --export --palette <pal> --source <indices> --size <W>x<H> --out <png>
//
// --palette   the game palette: 768 bytes of 0..63 (as in the DAT; x4 as tools/palletelight) or --palette-8bit
// --source    the original picture, palette indices, W x H (the upscaled one is a whole multiple of it)
// --colors    which palette colours a pixel may take (the original variants):
//               tile   only the colours used in the source picture (level1, bl128n0-0)
//               ranges a pixel whose source pixel is <= --water-last takes 0..water-last, the others the rest
//                      (level2 / level25, block128 and bl128f0-0: the water colours stay water)
//               from12 the colours from water-last+1 up (level4, bl128c0-0)
//               all    any colour (the sky, convertpal-sky)
// --transparent  the transparent index (default 0, never chosen as a colour, as the original); pixels with
//               alpha < 128 get it (sprites). none: no transparency, every index may be chosen (the sky)
// --no-dither the nearest colour only (convertpal-sky)
// --export    the first step of the original (PalToPNG): the source picture to an RGBA PNG for the upscaler
//
// Build: x64 Native Tools prompt, in this folder: cl /O2 /EHsc /std:c++17 ConsoleApplication1.cpp /Fe:convertpal.exe
// (or the solution). PNG through stb of the main project (remc2/lib).

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include "../../../../remc2/lib/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../../../remc2/lib/stb_image_write.h"

namespace
{
	enum class Colors { Tile, Ranges, From12, All };

	struct Options
	{
		std::string palette, source, upscaled, out, preview;
		int width = 0, height = 0;
		bool palette8bit = false;
		Colors colors = Colors::Tile;
		int waterLast = 11;
		int transparent = 0; // -1: none
		bool dither = true;
		bool exportPng = false;
	};

	bool ReadFile(const std::string& path, std::vector<unsigned char>& data)
	{
		FILE* f = fopen(path.c_str(), "rb");
		if (!f)
			return false;
		fseek(f, 0, SEEK_END);
		long size = ftell(f);
		fseek(f, 0, SEEK_SET);
		data.resize(size > 0 ? size : 0);
		bool ok = size <= 0 || fread(data.data(), size, 1, f) == 1;
		fclose(f);
		return ok;
	}

	bool WriteFile(const std::string& path, const unsigned char* data, size_t size)
	{
		FILE* f = fopen(path.c_str(), "wb");
		if (!f)
			return false;
		bool ok = fwrite(data, size, 1, f) == 1;
		fclose(f);
		return ok;
	}

	// the original getIndexedColor / getIndexedColorL1: the colour of the smallest |dR|+|dG|+|dB|, the first on a tie
	template <typename It>
	int NearestColor(It first, It last, int r, int g, int b, const unsigned char* palette, int transparent)
	{
		int index = 0;
		int difference = 2147483647;
		for (It it = first; it != last; ++it)
		{
			const int i = *it;
			if (i == transparent)
				continue;
			int test = abs(r - palette[i * 3 + 0]) + abs(g - palette[i * 3 + 1]) + abs(b - palette[i * 3 + 2]);
			if (test < difference)
			{
				index = i;
				difference = test;
			}
		}
		return index;
	}

	void Usage()
	{
		printf("convertpal --palette <pal> --source <indices> --size <W>x<H> --upscaled <png> --out <indices>\n");
		printf("           [--colors tile|ranges|from12|all] [--water-last 11] [--transparent 0|none] [--no-dither]\n");
		printf("           [--palette-8bit] [--preview <png>]\n");
		printf("convertpal --export --palette <pal> --source <indices> --size <W>x<H> --out <png>\n");
	}
}

int main(int argc, char* argv[])
{
	Options o;
	for (int i = 1; i < argc; i++)
	{
		std::string a = argv[i];
		auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
		if (a == "--palette") o.palette = next();
		else if (a == "--palette-8bit") o.palette8bit = true;
		else if (a == "--source") o.source = next();
		else if (a == "--size") { std::string s = next(); sscanf(s.c_str(), "%dx%d", &o.width, &o.height); }
		else if (a == "--upscaled") o.upscaled = next();
		else if (a == "--out") o.out = next();
		else if (a == "--preview") o.preview = next();
		else if (a == "--water-last") o.waterLast = atoi(next().c_str());
		else if (a == "--no-dither") o.dither = false;
		else if (a == "--export") o.exportPng = true;
		else if (a == "--transparent") { std::string t = next(); o.transparent = t == "none" ? -1 : atoi(t.c_str()); }
		else if (a == "--colors")
		{
			std::string c = next();
			o.colors = c == "ranges" ? Colors::Ranges : c == "from12" ? Colors::From12 : c == "all" ? Colors::All : Colors::Tile;
		}
		else { Usage(); return 1; }
	}
	if (o.palette.empty() || o.source.empty() || o.out.empty() || o.width <= 0 || o.height <= 0 || (!o.exportPng && o.upscaled.empty()))
	{
		Usage();
		return 1;
	}

	// the palette in 0..255 (tools/palletelight: x4)
	std::vector<unsigned char> palette;
	if (!ReadFile(o.palette, palette) || palette.size() < 768)
	{
		printf("palette %s not read\n", o.palette.c_str());
		return 2;
	}
	palette.resize(768);
	if (!o.palette8bit)
		for (auto& c : palette)
			c = (unsigned char)(c * 4);
	const int colorCount = 256;

	std::vector<unsigned char> source;
	if (!ReadFile(o.source, source) || (int)source.size() < o.width * o.height)
	{
		printf("source %s not read or smaller than %dx%d\n", o.source.c_str(), o.width, o.height);
		return 2;
	}

	if (o.exportPng) // the original PalToPNG step
	{
		std::vector<unsigned char> rgba((size_t)o.width * o.height * 4);
		for (int i = 0; i < o.width * o.height; i++)
		{
			const int c = source[i];
			rgba[i * 4 + 0] = palette[c * 3 + 0];
			rgba[i * 4 + 1] = palette[c * 3 + 1];
			rgba[i * 4 + 2] = palette[c * 3 + 2];
			rgba[i * 4 + 3] = (o.transparent >= 0 && c == o.transparent) ? 0 : 255;
		}
		return stbi_write_png(o.out.c_str(), o.width, o.height, 4, rgba.data(), o.width * 4) ? 0 : 3;
	}

	int width, height, channels;
	unsigned char* pngbuffer = stbi_load(o.upscaled.c_str(), &width, &height, &channels, 4);
	if (!pngbuffer)
	{
		printf("upscaled %s not read\n", o.upscaled.c_str());
		return 2;
	}
	if (width % o.width || height % o.height || width / o.width != height / o.height)
	{
		printf("upscaled %dx%d is not a whole multiple of the source %dx%d\n", width, height, o.width, o.height);
		return 2;
	}
	const int scale = width / o.width;

	// the colours a pixel may take
	std::vector<int> usedColors; // --colors tile: the colours of the source picture (sorted, as the original)
	for (int k = 0; k < o.width * o.height; k++)
		if (std::find(usedColors.begin(), usedColors.end(), source[k]) == usedColors.end())
			usedColors.push_back(source[k]);
	std::sort(usedColors.begin(), usedColors.end());
	std::vector<int> range(colorCount);
	for (int k = 0; k < colorCount; k++)
		range[k] = k;

	std::vector<unsigned char> buffer((size_t)width * height);
	std::vector<unsigned char> buffer2((size_t)width * height * 4);

	// the two directional error diffusion of the original, line for line (row and column error buffers, serpentine)
	std::vector<float> colorRIerr(std::max(width, height) + 1, 0), colorGIerr(colorRIerr), colorBIerr(colorRIerr);
	std::vector<float> colorRJerr(std::max(width, height) + 1, 0), colorGJerr(colorRJerr), colorBJerr(colorRJerr);
	int colorRerr = 0, colorGerr = 0, colorBerr = 0;
	int j;
	for (int i = 0; i < height; i++)
	{
		for (int jx = 0; jx < width; jx++)
		{
			if (i % 2 == 0) j = jx;
			else j = width - 1 - jx;

			int colorR = pngbuffer[4 * (j + width * i) + 0];
			int colorG = pngbuffer[4 * (j + width * i) + 1];
			int colorB = pngbuffer[4 * (j + width * i) + 2];
			const bool clear = pngbuffer[4 * (j + width * i) + 3] < 128;

			float borderKoef = 40;
			if (colorRIerr[i] < -borderKoef) colorRIerr[i] = -borderKoef;
			if (colorGIerr[i] < -borderKoef) colorGIerr[i] = -borderKoef;
			if (colorBIerr[i] < -borderKoef) colorBIerr[i] = -borderKoef;

			if (colorRIerr[i] > borderKoef) colorRIerr[i] = borderKoef;
			if (colorGIerr[i] > borderKoef) colorGIerr[i] = borderKoef;
			if (colorBIerr[i] > borderKoef) colorBIerr[i] = borderKoef;

			// as the original: the second limit is on the row buffer at the column index (not the column buffer)
			borderKoef = 80;
			if (colorRIerr[j] < -borderKoef) colorRIerr[j] = -borderKoef;
			if (colorGIerr[j] < -borderKoef) colorGIerr[j] = -borderKoef;
			if (colorBIerr[j] < -borderKoef) colorBIerr[j] = -borderKoef;

			if (colorRIerr[j] > borderKoef) colorRIerr[j] = borderKoef;
			if (colorGIerr[j] > borderKoef) colorGIerr[j] = borderKoef;
			if (colorBIerr[j] > borderKoef) colorBIerr[j] = borderKoef;

			if (clear)
			{
				colorRIerr[i] = 0;
				colorGIerr[i] = 0;
				colorBIerr[i] = 0;

				colorRJerr[j] = 0;
				colorGJerr[j] = 0;
				colorBJerr[j] = 0;
			}

			if (clear && o.transparent >= 0) // new: a sprite's transparent pixel
			{
				buffer[i * width + j] = (unsigned char)o.transparent;
				buffer2[(i * width + j) * 4 + 3] = 0;
				continue;
			}

			float koef = o.dither ? 0.5f : 0.0f;

			colorRerr = (int)(koef * (colorRIerr[i] + colorRJerr[j]));
			colorGerr = (int)(koef * (colorGIerr[i] + colorGJerr[j]));
			colorBerr = (int)(koef * (colorBIerr[i] + colorBJerr[j]));

			colorRIerr[i] -= 0.5f * colorRerr;
			colorGIerr[i] -= 0.5f * colorGerr;
			colorBIerr[i] -= 0.5f * colorBerr;

			colorRJerr[j] -= 0.5f * colorRerr;
			colorGJerr[j] -= 0.5f * colorGerr;
			colorBJerr[j] -= 0.5f * colorBerr;

			const int r = colorR - colorRerr, g = colorG - colorGerr, b = colorB - colorBerr;
			const unsigned char originalColor = source[(i / scale) * o.width + (j / scale)];
			int x;
			switch (o.colors)
			{
			case Colors::Tile:
				x = NearestColor(usedColors.begin(), usedColors.end(), r, g, b, palette.data(), o.transparent);
				break;
			case Colors::Ranges:
				if (originalColor <= o.waterLast)
					x = NearestColor(range.begin(), range.begin() + o.waterLast + 1, r, g, b, palette.data(), o.transparent);
				else
					x = NearestColor(range.begin() + o.waterLast + 1, range.end(), r, g, b, palette.data(), o.transparent);
				break;
			case Colors::From12:
				x = NearestColor(range.begin() + o.waterLast + 1, range.end(), r, g, b, palette.data(), o.transparent);
				break;
			default:
				x = NearestColor(range.begin(), range.end(), r, g, b, palette.data(), o.transparent);
				break;
			}
			buffer[i * width + j] = (unsigned char)x;

			if (o.dither)
			{
				colorRIerr[i] += (palette[x * 3 + 0] - colorR) * 0.5f;
				colorGIerr[i] += (palette[x * 3 + 1] - colorG) * 0.5f;
				colorBIerr[i] += (palette[x * 3 + 2] - colorB) * 0.5f;

				colorRJerr[j] += (palette[x * 3 + 0] - colorR) * 0.5f;
				colorGJerr[j] += (palette[x * 3 + 1] - colorG) * 0.5f;
				colorBJerr[j] += (palette[x * 3 + 2] - colorB) * 0.5f;
			}

			buffer2[(i * width + j) * 4] = palette[x * 3 + 0];
			buffer2[(i * width + j) * 4 + 1] = palette[x * 3 + 1];
			buffer2[(i * width + j) * 4 + 2] = palette[x * 3 + 2];
			buffer2[(i * width + j) * 4 + 3] = 255;
		}
	}
	stbi_image_free(pngbuffer);

	if (!WriteFile(o.out, buffer.data(), buffer.size()))
	{
		printf("%s not written\n", o.out.c_str());
		return 3;
	}
	if (!o.preview.empty())
		stbi_write_png(o.preview.c_str(), width, height, 4, buffer2.data(), width * 4);
	return 0;
}
