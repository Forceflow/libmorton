#pragma once

// Libmorton - Methods to encode/decode 64-bit morton codes from/to 32-bit (x,y) coordinates
// Warning: morton.h will always point to the functions that use the fastest available method.

#include <algorithm>
#include <stdint.h>
#include <math.h>
#include "morton2D_LUTs.h"
#include "morton_common.h"

#define EIGHTBITMASK (morton) 0x000000FF

namespace libmorton {

	// Encode methods
	template<typename morton, typename coord> inline morton m2D_e_sLUT(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_sLUT_ET(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_LUT(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_LUT_ET(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_magicbits(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_for(const coord x, const coord y);
	template<typename morton, typename coord> inline morton m2D_e_for_ET(const coord x, const coord y);

	// Decode methods
	template<typename morton, typename coord> inline void m2D_d_sLUT(const morton m, coord& x, coord& y);
	template<typename morton, typename coord> inline void m2D_d_sLUT_ET(const morton m, coord& x, coord& y);
	template<typename morton, typename coord> inline void m2D_d_LUT(const morton m, coord& x, coord& y);
	template<typename morton, typename coord> inline void m2D_d_LUT_ET(const morton m, coord& x, coord& y);
	template<typename morton, typename coord> inline void m2D_d_magicbits(const morton m, coord& x, coord& y);
	template<typename morton, typename coord> inline void m2D_d_for(const morton m, coord& x, coord& y);

	// ENCODE 2D Morton code : Pre-shifted LookUpTable (sLUT)
	template<typename morton, typename coord>
	inline morton m2D_e_sLUT(const coord x, const coord y) {
		morton answer = 0;
		// Each iteration shifts answer left by 16 bits, so bytes beyond ceil(sizeof(morton)*8 / 16)
		// are shifted completely out of morton (at most 4 bytes for 64-bit, 2 bytes for 32-bit).
		constexpr unsigned int max_bytes = (sizeof(morton) + 1) / 2;
		constexpr unsigned int loops = (sizeof(coord) < max_bytes) ? sizeof(coord) : max_bytes;
		for (unsigned int i = loops; i > 0; --i) {
			unsigned int shift = (i - 1) * 8;
			answer =
				answer << 16 |
				Morton2D_encode_y_256[(y >> shift) & EIGHTBITMASK] |
				Morton2D_encode_x_256[(x >> shift) & EIGHTBITMASK];
		}
		return answer;
	}

	// ENCODE 2D Morton code : LookUpTable (LUT)
	template<typename morton, typename coord>
	inline morton m2D_e_LUT(const coord x, const coord y) {
		morton answer = 0;
		constexpr unsigned int max_bytes = (sizeof(morton) + 1) / 2;
		constexpr unsigned int loops = (sizeof(coord) < max_bytes) ? sizeof(coord) : max_bytes;
		for (unsigned int i = loops; i > 0; --i) {
			unsigned int shift = (i - 1) * 8;
			answer =
				answer << 16 |
				(Morton2D_encode_x_256[(y >> shift) & EIGHTBITMASK] << morton(1)) |
				(Morton2D_encode_x_256[(x >> shift) & EIGHTBITMASK]);
		}
		return answer;
	}

	// HELPER METHOD for Early Termination LUT Encode
	template<typename morton, typename coord, typename lut>
	inline morton compute2D_ET_LUT_encode(const coord c, const lut *LUT) {
		unsigned long maxbit = 0;
		if (findFirstSetBit<coord>(c, &maxbit) == 0) { return 0; }
		morton answer = 0;
		unsigned int i = 0;
		while (maxbit >= i) {
			answer |= ((morton)LUT[(c >> i) & EIGHTBITMASK]) << i * 2;
			i += 8;
		}
		return answer;
	}

	// ENCODE 2D Morton code : Pre-shifted LUT (Early termination version)
	// This version tries to terminate early when there are no more bits to process
	// Figuring this out is probably too costly in most cases.
	template<typename morton, typename coord>
	inline morton m2D_e_sLUT_ET(const coord x, const coord y) {
		morton answer_x = compute2D_ET_LUT_encode<morton, coord>(x, Morton2D_encode_x_256);
		morton answer_y = compute2D_ET_LUT_encode<morton, coord>(y, Morton2D_encode_y_256);
		return answer_y | answer_x;
	}

	// ENCODE 2D Morton code : LUT (Early termination version)
	template<typename morton, typename coord>
	inline morton m2D_e_LUT_ET(const coord x, const coord y) {
		morton answer_x = compute2D_ET_LUT_encode<morton, coord>(x, Morton2D_encode_x_256);
		morton answer_y = compute2D_ET_LUT_encode<morton, coord>(y, Morton2D_encode_x_256);
		return (answer_y << 1) | answer_x;
	}

	// Magicbits masks (2D encode/decode)
	static constexpr uint_fast32_t magicbit2D_masks32[6] = { 0xFFFFFFFF, 0x0000FFFF, 0x00FF00FF, 0x0F0F0F0F, 0x33333333, 0x55555555 };
	static constexpr uint_fast64_t magicbit2D_masks64[6] = { 0x00000000FFFFFFFF, 0x0000FFFF0000FFFF, 0x00FF00FF00FF00FF, 0x0F0F0F0F0F0F0F0F, 0x3333333333333333, 0x5555555555555555 };

	namespace detail {
		template<bool Is64>
		struct Magic2D;

		template<>
		struct Magic2D<false> {
			template<typename morton, typename coord>
			static inline morton split(const coord a) {
				uint32_t x = static_cast<uint32_t>(a) & 0x0000FFFFU;
				x = (x | (x << 8)) & 0x00FF00FFU;
				x = (x | (x << 4)) & 0x0F0F0F0FU;
				x = (x | (x << 2)) & 0x33333333U;
				x = (x | (x << 1)) & 0x55555555U;
				return static_cast<morton>(x);
			}

			template<typename morton, typename coord>
			static inline coord compact(const morton m) {
				uint32_t x = static_cast<uint32_t>(m) & 0x55555555U;
				x = (x ^ (x >> 1)) & 0x33333333U;
				x = (x ^ (x >> 2)) & 0x0F0F0F0FU;
				x = (x ^ (x >> 4)) & 0x00FF00FFU;
				x = (x ^ (x >> 8)) & 0x0000FFFFU;
				return static_cast<coord>(x);
			}

			template<typename morton, typename coord>
			static inline void decode(const morton m, coord& ox, coord& oy) {
				constexpr uint32_t m5 = 0x55555555U;
				constexpr uint32_t m4 = 0x33333333U;
				constexpr uint32_t m3 = 0x0F0F0F0FU;
				constexpr uint32_t m2 = 0x00FF00FFU;
				constexpr uint32_t m1 = 0x0000FFFFU;
				uint32_t m32 = static_cast<uint32_t>(m);
				uint32_t x = m32 & m5;
				uint32_t y = (m32 >> 1) & m5;
				x = (x ^ (x >> 1)) & m4; y = (y ^ (y >> 1)) & m4;
				x = (x ^ (x >> 2)) & m3; y = (y ^ (y >> 2)) & m3;
				x = (x ^ (x >> 4)) & m2; y = (y ^ (y >> 4)) & m2;
				ox = static_cast<coord>((x ^ (x >> 8)) & m1);
				oy = static_cast<coord>((y ^ (y >> 8)) & m1);
			}
		};

		template<>
		struct Magic2D<true> {
			template<typename morton, typename coord>
			static inline morton split(const coord a) {
				uint64_t x = static_cast<uint64_t>(a) & 0x00000000FFFFFFFFULL;
				x = (x | (x << 16)) & 0x0000FFFF0000FFFFULL;
				x = (x | (x << 8)) & 0x00FF00FF00FF00FFULL;
				x = (x | (x << 4)) & 0x0F0F0F0F0F0F0F0FULL;
				x = (x | (x << 2)) & 0x3333333333333333ULL;
				x = (x | (x << 1)) & 0x5555555555555555ULL;
				return static_cast<morton>(x);
			}

			template<typename morton, typename coord>
			static inline coord compact(const morton m) {
				uint64_t x = static_cast<uint64_t>(m) & 0x5555555555555555ULL;
				x = (x ^ (x >> 1)) & 0x3333333333333333ULL;
				x = (x ^ (x >> 2)) & 0x0F0F0F0F0F0F0F0FULL;
				x = (x ^ (x >> 4)) & 0x00FF00FF00FF00FFULL;
				x = (x ^ (x >> 8)) & 0x0000FFFF0000FFFFULL;
				x = (x ^ (x >> 16)) & 0x00000000FFFFFFFFULL;
				return static_cast<coord>(x);
			}

			template<typename morton, typename coord>
			static inline void decode(const morton m, coord& ox, coord& oy) {
				constexpr uint64_t m5 = 0x5555555555555555ULL;
				constexpr uint64_t m4 = 0x3333333333333333ULL;
				constexpr uint64_t m3 = 0x0F0F0F0F0F0F0F0FULL;
				constexpr uint64_t m2 = 0x00FF00FF00FF00FFULL;
				constexpr uint64_t m1 = 0x0000FFFF0000FFFFULL;
				constexpr uint64_t m0 = 0x00000000FFFFFFFFULL;
				uint64_t m64 = static_cast<uint64_t>(m);
				uint64_t x = m64 & m5;
				uint64_t y = (m64 >> 1) & m5;
				x = (x ^ (x >> 1)) & m4; y = (y ^ (y >> 1)) & m4;
				x = (x ^ (x >> 2)) & m3; y = (y ^ (y >> 2)) & m3;
				x = (x ^ (x >> 4)) & m2; y = (y ^ (y >> 4)) & m2;
				x = (x ^ (x >> 8)) & m1; y = (y ^ (y >> 8)) & m1;
				ox = static_cast<coord>((x ^ (x >> 16)) & m0);
				oy = static_cast<coord>((y ^ (y >> 16)) & m0);
			}
		};
	} // namespace detail

	// HELPER METHOD for Magic bits encoding - split by 2
	template<typename morton, typename coord>
	inline morton morton2D_SplitBy2Bits(const coord a) {
		return detail::Magic2D<(sizeof(morton) > 4)>::template split<morton, coord>(a);
	}

	// ENCODE 2D Morton code : Magic bits
	template<typename morton, typename coord>
	inline morton m2D_e_magicbits(const coord x, const coord y) {
		return morton2D_SplitBy2Bits<morton, coord>(x) | (morton2D_SplitBy2Bits<morton, coord>(y) << 1);
	}

	// ENCODE 2D 32-bit morton code - alternative version by JarkkoPFC - https://gist.github.com/JarkkoPFC/0e4e599320b0cc7ea92df45fb416d79a
	// This uses the same technique as the magicbits method, but uses the upper part of a 64-bit type to split the y coordinate, 
	// the lower part to split the x coordinate, then merges them back together.
	inline uint_fast32_t m2D_e_magicbits_combined(uint_fast16_t x, uint_fast16_t y) {
		uint_fast64_t m = x | (uint_fast64_t(y) << 32); // put Y in upper 32 bits, X in lower 32 bits
		m = (m | (m << 8)) & magicbit2D_masks64[2];
		m = (m | (m << 4)) & magicbit2D_masks64[3];
		m = (m | (m << 2)) & magicbit2D_masks64[4];
		m = (m | (m << 1)) & magicbit2D_masks64[5];
		m = m | (m >> 31); // merge X and Y back together
		// hard cut off to 32 bits, because on some systems uint_fast32_t will be a 64-bit type, and we don't want to retain split Y-version in the upper 32 bits.
		m = m & 0x00000000FFFFFFFF; 
		return uint_fast32_t(m);
	}

	// ENCODE 2D Morton code : For Loop
	template<typename morton, typename coord>
	inline morton m2D_e_for(const coord x, const coord y) {
		morton answer = 0;
		unsigned int checkbits = (unsigned int)floor(sizeof(morton) * 4.0f);
		for (unsigned int i = 0; i < checkbits; ++i) {
			morton mshifted = static_cast<morton>(0x1) << i; // Here we need to cast 0x1 to 64bits, otherwise there is a bug when morton code is larger than 32 bits
			unsigned int shift = i; // because you have to shift back i and forth 2*i
			answer |=
				((x & mshifted) << shift)
				| ((y & mshifted) << (shift + 1));
		}
		return answer;
	}

	// ENCODE 2D Morton code : For Loop (Early termination version)
	template<typename morton, typename coord>
	inline morton m2D_e_for_ET(const coord x, const coord y) {
		morton answer = 0;
		unsigned long x_max = 0, y_max = 0;
		unsigned int checkbits = sizeof(morton) * 4;
		findFirstSetBit<morton>(x, &x_max);
		findFirstSetBit<morton>(y, &y_max);
		checkbits = std::min(static_cast<unsigned long>(checkbits), std::max(x_max, y_max) + 1ul);
		for (unsigned int i = 0; i < checkbits; ++i) {
			morton m_shifted = static_cast<morton>(0x1) << i; // Here we need to cast 0x1 to 64bits, otherwise there is a bug when morton code is larger than 32 bits
			unsigned int shift = i;
			answer |= ((x & m_shifted) << shift)
				| ((y & m_shifted) << (shift + 1));
		}
		return answer;
	}

	// HELPER METHODE for LUT decoding
	template<typename morton, typename coord>
	inline coord morton2D_DecodeCoord_LUT256(const morton m, const uint_fast8_t *LUT, const unsigned int startshift) {
		morton a = 0;
		unsigned int loops = sizeof(morton);
		for (unsigned int i = 0; i < loops; ++i) {
			a |= ((morton)LUT[(m >> ((i * 8) + startshift)) & EIGHTBITMASK] << (4 * i));
		}
		return static_cast<coord>(a);
	}

	// DECODE 2D Morton code : Shifted LUT
	template<typename morton, typename coord>
	inline void m2D_d_sLUT(const morton m, coord& x, coord& y) {
		x = morton2D_DecodeCoord_LUT256<morton, coord>(m, Morton2D_decode_x_256, 0);
		y = morton2D_DecodeCoord_LUT256<morton, coord>(m, Morton2D_decode_y_256, 0);
	}

	// DECODE 2D 64-bit morton code : LUT
	template<typename morton, typename coord>
	inline void m2D_d_LUT(const morton m, coord& x, coord& y) {
		x = morton2D_DecodeCoord_LUT256<morton, coord>(m, Morton2D_decode_x_256, 0);
		y = morton2D_DecodeCoord_LUT256<morton, coord>(m, Morton2D_decode_x_256, 1);
	}

	// DECODE 2D Morton code : Shifted LUT (early termination)
	template<typename morton, typename coord>
	inline void m2D_d_sLUT_ET(const morton m, coord& x, coord& y) {
		x = 0; y = 0;
		unsigned long firstbit_location = 0;
		if (!findFirstSetBit<morton>(m, &firstbit_location)) { return; }
		unsigned int i = 0;
		unsigned int shiftback = 0;
		while (firstbit_location > i) {
			morton m_shifted = (m >> i) & EIGHTBITMASK;
			x |= (coord)Morton2D_decode_x_256[m_shifted] << shiftback;
			y |= (coord)Morton2D_decode_y_256[m_shifted] << shiftback;
			shiftback += 4;
			i += 8;
		}
	}

	// DECODE 2D Morton code : LUT (early termination)
	template<typename morton, typename coord>
	inline void m2D_d_LUT_ET(const morton m, coord& x, coord& y) {
		x = 0; y = 0;
		unsigned long firstbit_location = 0;
		if (!findFirstSetBit<morton>(m, &firstbit_location)) { return; }
		unsigned int i = 0;
		unsigned int shiftback = 0;
		while (firstbit_location > i) {
			x |= (coord)Morton2D_decode_x_256[(m >> i) & EIGHTBITMASK] << shiftback;
			y |= (coord)Morton2D_decode_x_256[(m >> (i + 1)) & EIGHTBITMASK] << shiftback;
			shiftback += 4;
			i += 8;
		}
	}

	// HELPER method for Magicbits decoding
	template<typename morton, typename coord>
	static inline coord morton2D_GetSecondBits(const morton m) {
		return detail::Magic2D<(sizeof(morton) > 4)>::template compact<morton, coord>(m);
	}

	// DECODE 2D Morton code : Magic bits
	// This method splits the morton codes bits by using certain patterns (magic bits)
	template<typename morton, typename coord>
	inline void m2D_d_magicbits(const morton m, coord& x, coord& y) {
		detail::Magic2D<(sizeof(morton) > 4)>::decode(m, x, y);
	}

	// DECODE 2D 32-bit morton code - alternative version by JarkkoPFC - https://gist.github.com/JarkkoPFC/0e4e599320b0cc7ea92df45fb416d79a
	inline void m2D_d_magicbits_combined(const uint_fast32_t morton, uint_fast16_t& x, uint_fast16_t& y) {
		uint_fast64_t res = (morton | (uint_fast64_t(morton) << 31)) & magicbit2D_masks64[5];
		res = (res | (res >> 1)) & magicbit2D_masks64[4];
		res = (res | (res >> 2)) & magicbit2D_masks64[3];
		res = (res | (res >> 4)) & magicbit2D_masks64[2];
		res = res | (res >> 8);
		x = uint_fast16_t(res) & 0xFFFF;
		y = (uint_fast16_t(res >> 32)) & 0xFFFF;
	}

	// DECODE 2D morton code : For loop
	template<typename morton, typename coord>
	inline void m2D_d_for(const morton m, coord& x, coord& y) {
		x = 0; y = 0;
		unsigned int checkbits = sizeof(morton) * 4;
		for (unsigned int i = 0; i < checkbits; ++i) {
			morton selector = 1;
			unsigned int shift_selector = 2 * i;
			x |= (m & (selector << shift_selector)) >> i;
			y |= (m & (selector << (shift_selector + 1))) >> (i + 1);
		}
	}

	// DECODE 3D Morton code : For loop (Early termination version)
	template<typename morton, typename coord>
	inline void m2D_d_for_ET(const morton m, coord& x, coord& y) {
		x = 0; y = 0;
		unsigned long firstbit_location = 0;
		if (!findFirstSetBit<morton>(m, &firstbit_location)) return;
		float defaultbits = sizeof(morton) * 4;
		unsigned int checkbits = static_cast<unsigned int>(std::min(defaultbits, firstbit_location / 2.0f));
		for (unsigned int i = 0; i <= checkbits; ++i) {
			morton selector = 1;
			unsigned int shift_selector = 2 * i;
			x |= (m & (selector << shift_selector)) >> i;
			y |= (m & (selector << (shift_selector + 1))) >> (i + 1);
		}
	}
}
