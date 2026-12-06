#include "TmapAnimation.h"

#include <stdexcept>

namespace
{
	const uint16_t kChunkSize = 0xAF12;  // sets the width and height of the frames
	const uint16_t kChunkFrame = 0xF1FA; // one frame
	const uint16_t kChunkDelta = 7;      // changed words, line by line
	const uint16_t kChunkByteRun = 15;   // the whole picture, run length coded
	const size_t kNoFrame = size_t(-1);

	const uint8_t kFlagAnimated = 1;
	const uint8_t kFlagDrawn = 8;
	const uint8_t kFlagGroup = 0x20;

	// bounds checked access to the tmap (the game does not check, a bad stream would write over other memory)
	uint8_t ReadByte(const std::vector<uint8_t>& data, size_t pos)
	{
		if (pos >= data.size())
			throw std::out_of_range("the animation reads beyond the tmap");
		return data[pos];
	}

	uint16_t ReadWord(const std::vector<uint8_t>& data, size_t pos)
	{
		return uint16_t(ReadByte(data, pos) | (ReadByte(data, pos + 1) << 8));
	}

	void WriteByte(std::vector<uint8_t>& data, size_t pos, uint8_t value)
	{
		if (pos >= data.size())
			throw std::out_of_range("the animation writes beyond the tmap");
		data[pos] = value;
	}

	void WriteWord(std::vector<uint8_t>& data, size_t pos, uint16_t value)
	{
		WriteByte(data, pos, uint8_t(value));
		WriteByte(data, pos + 1, uint8_t(value >> 8));
	}
}

TmapAnimator::TmapAnimator(std::vector<Tmap>& tmaps)
	: m_tmaps(tmaps), m_animations(tmaps.size())
{
}

bool TmapAnimator::Start(int index)
{
	Tmap& tmap = m_tmaps[index];
	Animation& animation = m_animations[index];
	size_t pixels = size_t(tmap.Width()) * tmap.Height();
	if (tmap.data.size() < pixels + 8)
	{
		m_warnings.push_back("tmap " + std::to_string(index) + ": animated, but no frames after the picture");
		return false;
	}
	animation.active = true;
	animation.frames = ReadWord(tmap.data, pixels + 6);
	animation.start = uint32_t(pixels + 6);
	animation.pos = animation.start;
	animation.frame = 1;
	animation.width = tmap.Width();
	return true;
}

void TmapAnimator::Tick()
{
	for (Tmap& tmap : m_tmaps)
	{
		if (tmap.Loaded())
			tmap.Flags() |= kFlagDrawn;
	}

	const size_t count = m_tmaps.size();
	for (size_t index = 0; index < count; index++)
	{
		Tmap& tmap = m_tmaps[index];
		if (!tmap.Loaded() || !(tmap.Flags() & kFlagDrawn))
			continue;

		if (!(tmap.Flags() & kFlagGroup))
		{
			tmap.Flags() &= ~kFlagDrawn;
			if (tmap.Flags() & kFlagAnimated)
				Step(int(index));
			continue;
		}

		// a group animates together: all its tmaps from the first one, then the pass goes on after the group
		const uint16_t group = tmap.group;
		size_t member = group;
		for (; member < count && m_tmaps[member].group == group; member++)
		{
			Tmap& other = m_tmaps[member];
			if (!other.Loaded())
				continue;
			other.Flags() &= ~kFlagDrawn;
			if (other.Flags() & kFlagAnimated)
				Step(int(member));
		}
		index = member - 1;
	}
}

void TmapAnimator::Step(int index)
{
	Animation& animation = m_animations[index];
	if (!animation.active)
		return;

	if (int16_t(animation.frame) > int16_t(animation.frames))
	{
		animation.frame = 1;
		animation.pos = animation.start;
	}
	if (animation.pos == kNoFrame)
	{
		m_warnings.push_back("tmap " + std::to_string(index) + ": no frame after frame " + std::to_string(animation.frame - 1));
		animation.active = false;
		return;
	}

	FrameState state;
	state.width = animation.width;
	state.height = 0;
	try
	{
		const size_t pixels = 6;
		size_t next = DecodeFrame(m_tmaps[index].data, pixels, pixels + animation.pos, state);
		animation.pos = next == kNoFrame ? kNoFrame : uint32_t(next - pixels);
		animation.frame++;
	}
	catch (const std::exception& e)
	{
		m_warnings.push_back("tmap " + std::to_string(index) + " frame " + std::to_string(animation.frame) + ": " + e.what());
		animation.active = false;
	}
}

// returns the position after the frame, kNoFrame when the stream has no frame there
size_t TmapAnimator::DecodeFrame(std::vector<uint8_t>& data, size_t pixels, size_t pos, FrameState& state)
{
	uint16_t type;
	while (true)
	{
		type = ReadWord(data, pos + 4);
		pos += 6;
		if (type != kChunkSize)
			break;
		state.width = ReadWord(data, pos + 2);
		state.height = ReadWord(data, pos + 4);
		pos += 6;
	}
	if (type != kChunkFrame)
		return kNoFrame;

	uint16_t chunks = ReadWord(data, pos);
	pos += 2 + 8;
	while (chunks--)
	{
		uint16_t size = ReadWord(data, pos); // the game uses the low word of the u32 size
		uint16_t chunkType = ReadWord(data, pos + 4);
		pos += 6;
		switch (chunkType)
		{
		case kChunkDelta:
			pos = DecodeDelta(data, pixels, pos, state);
			break;
		case kChunkByteRun:
			DecodeByteRun(data, pixels, pos, state);
			pos += int(size) - 6;
			break;
		default:
			pos += int(size) - 6;
			break;
		}
	}
	return pos;
}

// FLC delta (words): u16 lines, per line opcodes; < 0 with 0x4000 skips lines, < 0 without it sets the last byte of
// the line, >= 0 is the count of packets: u8 skip, i8 count (> 0 words copied, <= 0 one word repeated -count times)
size_t TmapAnimator::DecodeDelta(std::vector<uint8_t>& data, size_t pixels, size_t pos, const FrameState& state)
{
	const size_t stride = state.width;
	size_t line = pixels;
	int16_t lines = int16_t(ReadWord(data, pos));
	pos += 2;
	do
	{
		int16_t opcode;
		size_t lineStart;
		while (true)
		{
			opcode = int16_t(ReadWord(data, pos));
			pos += 2;
			lineStart = line;
			if (opcode >= 0)
				break;
			if (opcode & 0x4000)
			{
				line += stride * size_t(-opcode);
				continue;
			}
			// the last byte of the line; the game then takes the same (negative) word as the packet count
			WriteByte(data, line + stride - 1, uint8_t(opcode));
			break;
		}

		size_t out = line;
		for (int16_t packets = opcode; packets; packets--)
		{
			out += ReadByte(data, pos);
			int8_t count = int8_t(ReadByte(data, pos + 1));
			pos += 2;
			if (count > 0)
			{
				for (int i = 0; i < count; i++, pos += 2, out += 2)
					WriteWord(data, out, ReadWord(data, pos));
			}
			else
			{
				uint16_t value = ReadWord(data, pos);
				pos += 2;
				int repeat = count == 0 ? 256 : -count;
				for (int i = 0; i < repeat; i++, out += 2)
					WriteWord(data, out, value);
			}
		}
		line = lineStart + stride;
	} while (--lines);
	return pos;
}

// FLC byte run: per line u8 (ignored), then i8 count (> 0 one byte repeated, <= 0 bytes copied) until the width
size_t TmapAnimator::DecodeByteRun(std::vector<uint8_t>& data, size_t pixels, size_t pos, const FrameState& state)
{
	size_t out = pixels;
	int16_t lines = int16_t(state.height);
	do
	{
		pos++;
		int16_t left = int16_t(state.width);
		do
		{
			uint8_t count = ReadByte(data, pos++);
			if (int8_t(count) > 0)
			{
				left -= count;
				uint8_t value = ReadByte(data, pos++);
				for (int i = 0; i < count; i++)
					WriteByte(data, out++, value);
			}
			else
			{
				int copy = count == 0 ? 256 : 256 - count;
				left -= int16_t(copy);
				for (int i = 0; i < copy; i++)
					WriteByte(data, out++, ReadByte(data, pos++));
			}
		} while (left);
	} while (--lines);
	return pos;
}
