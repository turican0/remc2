#pragma once

// The animated tmaps (water, lava, fire, ...) as the games animate them (MC2 InitTmapAnimation_721C0, the frame
// step 72350 / 76619 and the per frame pass 715B0; MC1 has the same code at 10D40).
//
// A tmap in memory:
//   +0  u8  flags: 1 = animated, 8 = drawn in this frame, 0x20 = the whole group animates together
//   +2  u16 width
//   +4  u16 height
//   +6  width * height pixels (palette indices)
//   then (animated only) u16 frame count, and at pixels + width * height + 6 an FLC like stream of frames that
//   change the pixels in place: [u32 size, u16 0xAF12, u16 ?, u16 width, u16 height] sets the size of the frame,
//   [u32 size, u16 0xF1FA, u16 chunks, 8 bytes] is a frame, its chunks [u32 size, u16 type]: 7 = delta (words),
//   15 = byte run (the whole picture), others skipped.

#include <cstdint>
#include <string>
#include <vector>

struct Tmap
{
	std::vector<uint8_t> data; // header + pixels (+ animation), empty when the slot has no tmap
	uint16_t group = 0;        // the first tmap of its group (TAB +8)

	bool Loaded() const { return data.size() >= 6; }
	uint8_t& Flags() { return data[0]; }
	uint16_t Width() const { return uint16_t(data[2] | (data[3] << 8)); }
	uint16_t Height() const { return uint16_t(data[4] | (data[5] << 8)); }
	size_t PictureSize() const { return size_t(Width()) * Height() + 6; } // header + pixels
};

class TmapAnimator
{
public:
	explicit TmapAnimator(std::vector<Tmap>& tmaps);

	// starts the animation of an animated tmap (flags & 1); false when it has no frames
	bool Start(int index);

	// one frame of the game: all loaded tmaps are drawn (flag 8) and each animated tmap moves to its next frame
	void Tick();

	// the problems found while decoding (the tmap stops animating), for the log
	const std::vector<std::string>& Warnings() const { return m_warnings; }

private:
	struct Animation
	{
		bool active = false;
		uint32_t start = 0;   // the first frame, from the pixels
		uint32_t pos = 0;     // the next frame, from the pixels
		uint16_t frames = 0;
		uint16_t frame = 1;   // the frame decoded next, 1..frames
		uint16_t width = 0;
	};

	// the frame size the stream sets (global in the game, reset before each frame)
	struct FrameState
	{
		uint16_t width = 0;
		uint16_t height = 0;
	};

	void Step(int index);
	size_t DecodeFrame(std::vector<uint8_t>& data, size_t pixels, size_t pos, FrameState& state);
	size_t DecodeDelta(std::vector<uint8_t>& data, size_t pixels, size_t pos, const FrameState& state);
	size_t DecodeByteRun(std::vector<uint8_t>& data, size_t pixels, size_t pos, const FrameState& state);

	std::vector<Tmap>& m_tmaps;
	std::vector<Animation> m_animations;
	std::vector<std::string> m_warnings;
};
