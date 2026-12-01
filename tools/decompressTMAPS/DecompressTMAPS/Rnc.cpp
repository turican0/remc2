#include "Rnc.h"

#include <cstdio>
#include <cstring>

namespace Rnc
{
	namespace
	{
		const uint32_t kSignature = 0x524E43; // "RNC"
		const size_t kInputPadding = 16;     // the bit reader looks up to 3 bytes ahead of the data

		const uint16_t kCrcTable[256] = {
			0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241, 0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
			0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40, 0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
			0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40, 0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
			0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641, 0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
			0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240, 0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
			0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41, 0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
			0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41, 0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
			0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640, 0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
			0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240, 0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
			0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41, 0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
			0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41, 0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
			0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640, 0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
			0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241, 0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
			0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40, 0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
			0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40, 0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
			0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641, 0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040
		};

		uint32_t ReadBigEndian32(const uint8_t* p)
		{
			return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
		}

		uint16_t ReadBigEndian16(const uint8_t* p)
		{
			return uint16_t((p[0] << 8) | p[1]);
		}

		uint16_t Crc(const uint8_t* data, size_t size)
		{
			uint16_t crc = 0;
			while (size--)
			{
				crc ^= *data++;
				crc = (crc >> 8) ^ kCrcTable[crc & 0xFF];
			}
			return crc;
		}

		uint32_t ReverseBits(uint32_t value, int count)
		{
			uint32_t result = 0;
			while (count--)
			{
				result = (result << 1) | (value & 1);
				value >>= 1;
			}
			return result;
		}

		struct HuffmanCode
		{
			uint32_t code = 0;
			uint16_t bitDepth = 0;
		};

		// The decoder of one block. The input is read in 0xFFFD byte windows plus 2 bytes of look ahead, the output
		// goes through a 0xFFFF byte dictionary window as in the original ProPack unpacker.
		class Decoder
		{
		public:
			Decoder(const uint8_t* packed, size_t packedSize, uint8_t* output)
				: m_input(packed), m_inputSize(packedSize), m_output(output)
			{
			}

			Error Run(int method, uint32_t unpackedSize, uint16_t expectedCrc);

		private:
			uint8_t ReadSourceByte();
			uint32_t InputBitsMethod1(int count);
			uint32_t InputBitsMethod2(int count);
			void MakeHuffmanTable(HuffmanCode* table, int count);
			uint32_t DecodeTable(const HuffmanCode* table);
			void WriteDecodedByte(uint8_t value);
			void FlushWindow();
			void RotateKey();
			void UnpackMethod1();
			void UnpackMethod2();
			void DecodeMatchCount();
			void DecodeMatchOffset();

			const uint8_t* m_input;
			size_t m_inputSize;
			size_t m_inputOffset = 0;
			uint8_t* m_output;
			size_t m_outputOffset = 0;

			std::vector<uint8_t> m_block = std::vector<uint8_t>(0xFFFF);
			uint8_t* m_blockPos = nullptr;
			std::vector<uint8_t> m_decoded = std::vector<uint8_t>(0xFFFF);
			uint8_t* m_window = nullptr;
			uint16_t m_dictSize = 0x8000;

			uint32_t m_bitBuffer = 0;
			uint16_t m_bitCount = 0;
			uint16_t m_key = 0;
			uint32_t m_unpackedSize = 0;
			uint32_t m_processed = 0;
			uint16_t m_crc = 0;
			uint16_t m_matchCount = 0;
			uint16_t m_matchOffset = 0;

			HuffmanCode m_rawTable[16];
			HuffmanCode m_lenTable[16];
			HuffmanCode m_posTable[16];
		};

		uint8_t Decoder::ReadSourceByte()
		{
			if (m_blockPos == &m_block[0xFFFD])
			{
				size_t left = m_inputSize - m_inputOffset;
				size_t toRead = left <= 0xFFFD ? left : 0xFFFD;
				m_blockPos = m_block.data();
				memmove(m_blockPos, m_input + m_inputOffset, toRead);
				m_inputOffset += toRead;
				size_t lookAhead = left - toRead > 2 ? 2 : left - toRead;
				memmove(&m_block[toRead], m_input + m_inputOffset, lookAhead);
			}
			return *m_blockPos++;
		}

		uint32_t Decoder::InputBitsMethod2(int count)
		{
			uint32_t bits = 0;
			while (count--)
			{
				if (!m_bitCount)
				{
					m_bitBuffer = ReadSourceByte();
					m_bitCount = 8;
				}
				bits = (bits << 1) | ((m_bitBuffer & 0x80) ? 1 : 0);
				m_bitBuffer <<= 1;
				m_bitCount--;
			}
			return bits;
		}

		uint32_t Decoder::InputBitsMethod1(int count)
		{
			uint32_t bits = 0;
			uint32_t bit = 1;
			while (count--)
			{
				if (!m_bitCount)
				{
					uint8_t b1 = ReadSourceByte();
					uint8_t b2 = ReadSourceByte();
					m_bitBuffer = (m_blockPos[1] << 24) | (m_blockPos[0] << 16) | (b2 << 8) | b1;
					m_bitCount = 16;
				}
				if (m_bitBuffer & 1)
					bits |= bit;
				m_bitBuffer >>= 1;
				bit <<= 1;
				m_bitCount--;
			}
			return bits;
		}

		void Decoder::MakeHuffmanTable(HuffmanCode* table, int count)
		{
			for (int i = 0; i < count; i++)
				table[i] = HuffmanCode();

			int leaves = InputBitsMethod1(5);
			if (!leaves)
				return;
			if (leaves > 16)
				leaves = 16;
			for (int i = 0; i < leaves; i++)
				table[i].bitDepth = uint16_t(InputBitsMethod1(4));

			// canonical codes, assigned by the bit depth
			uint32_t value = 0;
			uint32_t divisor = 0x80000000;
			for (int bits = 1; bits <= 16; bits++, divisor >>= 1)
			{
				for (int i = 0; i < leaves; i++)
				{
					if (table[i].bitDepth == bits)
					{
						table[i].code = ReverseBits(value / divisor, bits);
						value += divisor;
					}
				}
			}
		}

		uint32_t Decoder::DecodeTable(const HuffmanCode* table)
		{
			for (uint32_t i = 0; i < 16; i++)
			{
				if (table[i].bitDepth && table[i].code == (m_bitBuffer & ((1u << table[i].bitDepth) - 1)))
				{
					InputBitsMethod1(table[i].bitDepth);
					if (i < 2)
						return i;
					return InputBitsMethod1(i - 1) | (1u << (i - 1));
				}
			}
			return 0; // corrupted data: no code matches
		}

		void Decoder::FlushWindow()
		{
			size_t size = m_window - &m_decoded[m_dictSize];
			memmove(m_output + m_outputOffset, &m_decoded[m_dictSize], size);
			m_outputOffset += size;
		}

		void Decoder::WriteDecodedByte(uint8_t value)
		{
			if (m_window == &m_decoded[0xFFFF])
			{
				FlushWindow();
				memmove(m_decoded.data(), m_window - m_dictSize, m_dictSize);
				m_window = &m_decoded[m_dictSize];
			}
			*m_window++ = value;
			m_crc = kCrcTable[(m_crc ^ value) & 0xFF] ^ (m_crc >> 8);
		}

		void Decoder::RotateKey()
		{
			m_key = (m_key & 1) ? uint16_t(0x8000 | (m_key >> 1)) : uint16_t(m_key >> 1);
		}

		void Decoder::UnpackMethod1()
		{
			while (m_processed < m_unpackedSize)
			{
				MakeHuffmanTable(m_rawTable, 16);
				MakeHuffmanTable(m_lenTable, 16);
				MakeHuffmanTable(m_posTable, 16);

				int subchunks = InputBitsMethod1(16);
				while (subchunks--)
				{
					uint32_t literals = DecodeTable(m_rawTable);
					m_processed += literals;
					if (literals)
					{
						while (literals--)
							WriteDecodedByte(uint8_t(m_key ^ ReadSourceByte()));
						RotateKey();
						m_bitBuffer = (((m_blockPos[2] << 16) | (m_blockPos[1] << 8) | m_blockPos[0]) << m_bitCount)
							| (m_bitBuffer & ((1u << m_bitCount) - 1));
					}
					if (subchunks)
					{
						m_matchOffset = uint16_t(DecodeTable(m_lenTable) + 1);
						m_matchCount = uint16_t(DecodeTable(m_posTable) + 2);
						m_processed += m_matchCount;
						while (m_matchCount--)
							WriteDecodedByte(m_window[-m_matchOffset]);
					}
				}
			}
			FlushWindow();
		}

		void Decoder::DecodeMatchCount()
		{
			m_matchCount = uint16_t(InputBitsMethod2(1) + 4);
			if (InputBitsMethod2(1))
				m_matchCount = uint16_t(((m_matchCount - 1) << 1) + InputBitsMethod2(1));
		}

		void Decoder::DecodeMatchOffset()
		{
			m_matchOffset = 0;
			if (InputBitsMethod2(1))
			{
				m_matchOffset = uint16_t(InputBitsMethod2(1));
				if (InputBitsMethod2(1))
				{
					m_matchOffset = uint16_t(((m_matchOffset << 1) | InputBitsMethod2(1)) | 4);
					if (!InputBitsMethod2(1))
						m_matchOffset = uint16_t((m_matchOffset << 1) | InputBitsMethod2(1));
				}
				else if (!m_matchOffset)
					m_matchOffset = uint16_t(InputBitsMethod2(1) + 2);
			}
			m_matchOffset = uint16_t(((m_matchOffset << 8) | ReadSourceByte()) + 1);
		}

		void Decoder::UnpackMethod2()
		{
			while (m_processed < m_unpackedSize)
			{
				while (true)
				{
					if (!InputBitsMethod2(1))
					{
						WriteDecodedByte(uint8_t(m_key ^ ReadSourceByte()));
						RotateKey();
						m_processed++;
						continue;
					}
					if (InputBitsMethod2(1))
					{
						if (InputBitsMethod2(1))
						{
							if (InputBitsMethod2(1))
							{
								m_matchCount = uint16_t(ReadSourceByte() + 8);
								if (m_matchCount == 8)
								{
									InputBitsMethod2(1);
									break;
								}
							}
							else
								m_matchCount = 3;
							DecodeMatchOffset();
						}
						else
						{
							m_matchCount = 2;
							m_matchOffset = uint16_t(ReadSourceByte() + 1);
						}
						m_processed += m_matchCount;
						while (m_matchCount--)
							WriteDecodedByte(m_window[-m_matchOffset]);
					}
					else
					{
						DecodeMatchCount();
						if (m_matchCount != 9)
						{
							DecodeMatchOffset();
							m_processed += m_matchCount;
							while (m_matchCount--)
								WriteDecodedByte(m_window[-m_matchOffset]);
						}
						else
						{
							uint32_t literals = (InputBitsMethod2(4) << 2) + 12;
							m_processed += literals;
							while (literals--)
								WriteDecodedByte(uint8_t(m_key ^ ReadSourceByte()));
							RotateKey();
						}
					}
				}
			}
			FlushWindow();
		}

		Error Decoder::Run(int method, uint32_t unpackedSize, uint16_t expectedCrc)
		{
			m_unpackedSize = unpackedSize;
			m_dictSize = 0x8000; // the original unpacker sets it before it knows the method
			m_blockPos = &m_block[0xFFFD];
			m_window = &m_decoded[m_dictSize];

			// the first two bits: locked, encrypted (the games use neither)
			uint32_t locked = method == 2 ? InputBitsMethod2(1) : InputBitsMethod1(1);
			if (locked)
				return Error::Locked;
			uint32_t keyed = method == 2 ? InputBitsMethod2(1) : InputBitsMethod1(1);
			if (keyed && !m_key)
				return Error::NeedsKey;

			if (method == 1)
				UnpackMethod1();
			else if (method == 2)
				UnpackMethod2();

			return m_crc == expectedCrc ? Error::None : Error::UnpackedCrc;
		}
	}

	bool IsPacked(const uint8_t* data, size_t size)
	{
		return size >= kHeaderSize && data[0] == 'R' && data[1] == 'N' && data[2] == 'C' && data[3] == 1;
	}

	uint32_t UnpackedSize(const uint8_t* header)
	{
		return ReadBigEndian32(header + 4);
	}

	uint32_t PackedSize(const uint8_t* header)
	{
		return ReadBigEndian32(header + 8);
	}

	std::vector<uint8_t> Unpack(const uint8_t* data, size_t size, Error* error)
	{
		Error result = Error::None;
		std::vector<uint8_t> output;
		if (size < kHeaderSize || (ReadBigEndian32(data) >> 8) != kSignature)
			result = Error::WrongHeader;
		else
		{
			int method = data[3] & 3;
			uint32_t unpackedSize = UnpackedSize(data);
			uint32_t packedSize = PackedSize(data);
			output.assign(unpackedSize + 0x10000, 0); // the window is flushed whole
			if (packedSize > size - kHeaderSize)
				result = Error::PackedSizeTooBig;
			else if (Crc(data + kHeaderSize, packedSize) != ReadBigEndian16(data + 14))
				result = Error::CorruptedData;
			else
			{
				std::vector<uint8_t> packed(data + kHeaderSize, data + kHeaderSize + packedSize);
				packed.resize(packedSize + kInputPadding, 0);
				Decoder decoder(packed.data(), packed.size(), output.data());
				result = decoder.Run(method, unpackedSize, ReadBigEndian16(data + 12));
			}
			output.resize(unpackedSize);
		}
		if (error)
			*error = result;
		return output;
	}

	std::vector<uint8_t> ReadFile(const char* path, Error* error)
	{
		std::vector<uint8_t> data;
		if (error)
			*error = Error::None;
		FILE* file = fopen(path, "rb");
		if (!file)
			return data;
		fseek(file, 0, SEEK_END);
		long size = ftell(file);
		fseek(file, 0, SEEK_SET);
		data.resize(size > 0 ? size : 0);
		if (size > 0 && fread(data.data(), size, 1, file) != 1)
			data.clear();
		fclose(file);
		if (IsPacked(data.data(), data.size()))
			return Unpack(data.data(), data.size(), error);
		return data;
	}

	const char* ErrorText(Error error)
	{
		switch (error)
		{
		case Error::None: return "ok";
		case Error::CorruptedData: return "corrupted packed data (CRC)";
		case Error::UnpackedCrc: return "unpacked CRC mismatch";
		case Error::WrongHeader: return "not an RNC block";
		case Error::PackedSizeTooBig: return "packed size beyond the data";
		case Error::Locked: return "locked block";
		case Error::NeedsKey: return "encrypted block";
		}
		return "unknown error";
	}
}
