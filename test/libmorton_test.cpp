// Libmorton Tests
// This is a program designed to test and benchmark the functionality offered by the libmorton library
//
// Jeroen Baert 2015

// Utility headers
#include "libmorton_test.h"
#include "test2D_correctness.h"
#include "test2D_performance.h"
#include "test3D_correctness.h"
#include "test3D_performance.h"

using namespace std;
using namespace std::chrono;
using namespace libmorton;

/// GLOBALS
// Program params
int MAXRUNSIZE = 256; // the max power of 2 we're going to run tests to (starting at 64)
size_t CURRENT_TEST_MAX; // current test run max
// Configuration
unsigned int times;
size_t total;
size_t RAND_POOL_SIZE = 10000;
// Runningsums
vector<uint_fast64_t> running_sums;
/// END GLOBALS

// 3D functions collections
vector<encode_3D_64_wrapper> f3D_64_encode; // 3D 64-bit encode functions
vector<encode_3D_32_wrapper> f3D_32_encode; // 3D 32_bit encode functions
vector<decode_3D_64_wrapper> f3D_64_decode; // 3D 64-bit decode functions
vector<decode_3D_32_wrapper> f3D_32_decode; // 3D 32_bit decode functions
// 2D functions collections
vector<encode_2D_64_wrapper> f2D_64_encode; // 2D 64-bit encode functions
vector<encode_2D_32_wrapper> f2D_32_encode; // 2D 32_bit encode functions
vector<decode_2D_64_wrapper> f2D_64_decode; // 2D 64-bit decode functions
vector<decode_2D_32_wrapper> f2D_32_decode; // 2D 32_bit decode functions

// Make a total of all running_sum checks and print it
// This is an elaborate way to ensure no function call gets optimized away
void printRunningSums(){
	uint_fast64_t t = 0;
	cout << "    Running sums check: ";
	for(size_t i = 0; i < running_sums.size(); i++) {
		t+= running_sums[i];
	}
	cout << t << endl;
}

void parseProgramParameters(int argc, char* argv[]) {
	if (argc > 1) {
		MAXRUNSIZE = atoi(argv[1]);
	}
}

void printHeader(){
	cout << "LIBMORTON TEST SUITE";
#if defined(_WIN64) || defined(__x86_64__)
	cout << " (64-bit version)";
#else
	cout << " (32-bit version)";
#endif
#if defined(_MSC_VER)
	cout << " (Compiler: MSVC " << _MSC_VER << ")" << endl;
#elif defined(__GNUC__)
    cout << " (Compiler: GCC) " << endl;
#endif
	cout << "++ Running tests until we've reached " << MAXRUNSIZE << "^3 codes" << endl;
}

// Register all the functions we want to be tested here!
void registerFunctions() {
	// Register 3D 64-bit encode functions	
	f3D_64_encode.push_back(encode_3D_64_wrapper("LUT Pre-shifted Early Termination", &m3D_e_sLUT_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("LUT Pre-shifted", &m3D_e_sLUT<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("LUT Early Termination", &m3D_e_LUT_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("LUT", &m3D_e_LUT<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("Magicbits", &m3D_e_magicbits<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("For ET", &m3D_e_for_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_encode.push_back(encode_3D_64_wrapper("For", &m3D_e_for<uint_fast64_t, uint_fast32_t>));

	// Register 3D 32-bit encode functions
	f3D_32_encode.push_back(encode_3D_32_wrapper("LUT Pre-shifted Early Termination", &m3D_e_sLUT_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("LUT Pre-shifted", &m3D_e_sLUT<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("LUT Early Termination", &m3D_e_LUT_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("LUT", &m3D_e_LUT<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("Magicbits", &m3D_e_magicbits<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("For ET", &m3D_e_for_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("For", &m3D_e_for<uint_fast32_t, uint_fast16_t>));
	
	// Register 3D 64-bit decode functions
	f3D_64_decode.push_back(decode_3D_64_wrapper("LUT Pre-shifted Early Termination", &m3D_d_sLUT_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("LUT Pre-shifted", &m3D_d_sLUT<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("LUT Early Termination", &m3D_d_LUT_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("LUT", &m3D_d_LUT<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("Magicbits", &m3D_d_magicbits<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("For ET", &m3D_d_for_ET<uint_fast64_t, uint_fast32_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("For", &m3D_d_for<uint_fast64_t, uint_fast32_t>));

	// Register 3D 32-bit decode functions
	f3D_32_decode.push_back(decode_3D_32_wrapper("LUT Pre-shifted Early Termination", &m3D_d_sLUT_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("LUT Pre-shifted", &m3D_d_sLUT<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("LUT Early Termination", &m3D_d_LUT_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("LUT", &m3D_d_LUT<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("Magicbits", &m3D_d_magicbits<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("For ET", &m3D_d_for_ET<uint_fast32_t, uint_fast16_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("For", &m3D_d_for<uint_fast32_t, uint_fast16_t>));

	// Register 3D BMI intrinsics if available
#if defined(__BMI2__) || defined(__AVX2__)
	f3D_64_encode.push_back(encode_3D_64_wrapper("BMI2 instruction set", &m3D_e_BMI<uint_fast64_t, uint_fast32_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("BMI2 instruction set", &m3D_e_BMI<uint_fast32_t, uint_fast16_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("BMI2 Instruction set", &m3D_d_BMI<uint_fast64_t, uint_fast32_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("BMI2 Instruction set", &m3D_d_BMI<uint_fast32_t, uint_fast16_t>));
#endif

	// Register 3D AVX512 intrinsics if available
#if defined(__AVX512BITALG__)
	f3D_64_encode.push_back(encode_3D_64_wrapper("AVX512 instruction set", &m3D_e_BITALG<uint_fast64_t, uint_fast32_t>));
	f3D_32_encode.push_back(encode_3D_32_wrapper("AVX512 instruction set", &m3D_e_BITALG<uint_fast32_t, uint_fast16_t>));
	f3D_64_decode.push_back(decode_3D_64_wrapper("AVX512 Instruction set", &m3D_d_BITALG<uint_fast64_t, uint_fast32_t>));
	f3D_32_decode.push_back(decode_3D_32_wrapper("AVX512 Instruction set", &m3D_d_BITALG<uint_fast32_t, uint_fast16_t>));
#endif

	// Register 2D 64-bit encode functions	
	f2D_64_encode.push_back(encode_2D_64_wrapper("LUT Pre-shifted Early Termination", &m2D_e_sLUT_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("LUT Pre-shifted", &m2D_e_sLUT<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("LUT Early Termination", &m2D_e_LUT_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("LUT", &m2D_e_LUT<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("Magicbits", &m2D_e_magicbits<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("For ET", &m2D_e_for_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_encode.push_back(encode_2D_64_wrapper("For", &m2D_e_for<uint_fast64_t, uint_fast32_t>));

	// Register 2D 32-bit encode functions
	f2D_32_encode.push_back(encode_2D_32_wrapper("LUT Pre-shifted Early Termination", &m2D_e_sLUT_ET<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("LUT Pre-shifted", &m2D_e_sLUT<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("LUT Early Termination", &m2D_e_LUT_ET<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("LUT", &m2D_e_LUT<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("Magicbits Combined", &m2D_e_magicbits_combined));
	f2D_32_encode.push_back(encode_2D_32_wrapper("Magicbits", &m2D_e_magicbits<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("For ET", &m2D_e_for_ET<uint_fast32_t, uint_fast16_t>));
	f2D_32_encode.push_back(encode_2D_32_wrapper("For", &m2D_e_for<uint_fast32_t, uint_fast16_t>));
	
	// Register 2D 64-bit decode functions
	f2D_64_decode.push_back(decode_2D_64_wrapper("LUT Pre-shifted Early Termination", &m2D_d_sLUT_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("LUT Pre-shifted", &m2D_d_sLUT<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("LUT Early Termination", &m2D_d_LUT_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("LUT", &m2D_d_LUT<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("Magicbits", &m2D_d_magicbits<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("For ET", &m2D_d_for_ET<uint_fast64_t, uint_fast32_t>));
	f2D_64_decode.push_back(decode_2D_64_wrapper("For", &m2D_d_for<uint_fast64_t, uint_fast32_t>));
	
	// Register 2D 32-bit decode functions
	f2D_32_decode.push_back(decode_2D_32_wrapper("LUT Shifted Early Termination", &m2D_d_sLUT_ET<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("LUT Pre-shifted", &m2D_d_sLUT<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("LUT Early Termination", &m2D_d_LUT_ET<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("LUT", &m2D_d_LUT<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("Magicbits Combined", &m2D_d_magicbits_combined));
	f2D_32_decode.push_back(decode_2D_32_wrapper("Magicbits", &m2D_d_magicbits<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("For", &m2D_d_for<uint_fast32_t, uint_fast16_t>));
	f2D_32_decode.push_back(decode_2D_32_wrapper("For ET", &m2D_d_for_ET<uint_fast32_t, uint_fast16_t>));

	// Also register default public morton.h dispatch stubs
	f3D_64_encode.push_back(encode_3D_64_wrapper("Default morton.h", &morton3D_64_encode));
	f3D_32_encode.push_back(encode_3D_32_wrapper("Default morton.h", &morton3D_32_encode));
	f3D_64_decode.push_back(decode_3D_64_wrapper("Default morton.h", &morton3D_64_decode));
	f3D_32_decode.push_back(decode_3D_32_wrapper("Default morton.h", &morton3D_32_decode));
	f2D_64_encode.push_back(encode_2D_64_wrapper("Default morton.h", &morton2D_64_encode));
	f2D_32_encode.push_back(encode_2D_32_wrapper("Default morton.h", &morton2D_32_encode));
	f2D_64_decode.push_back(decode_2D_64_wrapper("Default morton.h", &morton2D_64_decode));
	f2D_32_decode.push_back(decode_2D_32_wrapper("Default morton.h", &morton2D_32_decode));
	
}

// Check fixed-width instantiations, multi-bit patterns, and public dispatch edge cases
static bool checkFixedWidthAndEdgeCases() {
	printf("++ Checking fixed-width instantiations and boundary bit patterns ... ");
	bool ok = true;
	const uint64_t patterns3D64[] = {
		0ULL, 1ULL, 0x1FFFFFULL, 0x155555ULL, 0x0AAAAAULL, 0x00FF00ULL, 0x1F00FFULL, 0x100101ULL
	};
	for (uint64_t x : patterns3D64) {
		for (uint64_t y : patterns3D64) {
			uint64_t z = (x ^ (y >> 1)) & 0x1FFFFFULL;
			uint64_t ref = control_encode(x, y, z);
			ok &= (m3D_e_sLUT<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(z)) == ref);
			ok &= (m3D_e_LUT<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(z)) == ref);
			ok &= (m3D_e_magicbits<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(z)) == ref);
			ok &= (morton3D_64_encode(static_cast<uint_fast32_t>(x), static_cast<uint_fast32_t>(y), static_cast<uint_fast32_t>(z)) == ref);
			uint32_t dx = 0, dy = 0, dz = 0;
			m3D_d_magicbits<uint64_t, uint32_t>(ref, dx, dy, dz);
			ok &= (dx == x && dy == y && dz == z);
			uint_fast32_t fx = 0, fy = 0, fz = 0;
			morton3D_64_decode(ref, fx, fy, fz);
			ok &= (fx == x && fy == y && fz == z);
		}
	}
	const uint32_t patterns3D32[] = { 0U, 1U, 0x3FFU, 0x2AAU, 0x155U, 0x303U, 0x0FFU, 0x101U };
	for (uint32_t x : patterns3D32) {
		for (uint32_t y : patterns3D32) {
			uint32_t z = (x ^ y) & 0x3FFU;
			uint32_t ref = static_cast<uint32_t>(control_encode(static_cast<uint64_t>(x), static_cast<uint64_t>(y), static_cast<uint64_t>(z)));
			ok &= (m3D_e_sLUT<uint32_t, uint16_t>(static_cast<uint16_t>(x), static_cast<uint16_t>(y), static_cast<uint16_t>(z)) == ref);
			ok &= (m3D_e_LUT<uint32_t, uint16_t>(static_cast<uint16_t>(x), static_cast<uint16_t>(y), static_cast<uint16_t>(z)) == ref);
			ok &= (m3D_e_magicbits<uint32_t, uint16_t>(static_cast<uint16_t>(x), static_cast<uint16_t>(y), static_cast<uint16_t>(z)) == ref);
			ok &= (morton3D_32_encode(static_cast<uint_fast16_t>(x), static_cast<uint_fast16_t>(y), static_cast<uint_fast16_t>(z)) == ref);
			uint16_t dx = 0, dy = 0, dz = 0;
			m3D_d_magicbits<uint32_t, uint16_t>(ref, dx, dy, dz);
			ok &= (dx == x && dy == y && dz == z);
			uint_fast16_t fx = 0, fy = 0, fz = 0;
			morton3D_32_decode(ref, fx, fy, fz);
			ok &= (fx == x && fy == y && fz == z);
		}
	}
	const uint64_t patterns2D64[] = {
		0ULL, 1ULL, 0xFFFFFFFFULL, 0x55555555ULL, 0xAAAAAAAAULL, 0xFF00FF00ULL, 0x00FF00FFULL, 0x80000001ULL
	};
	for (uint64_t x : patterns2D64) {
		for (uint64_t y : patterns2D64) {
			uint64_t ref = control_encode(x, y);
			ok &= (m2D_e_sLUT<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y)) == ref);
			ok &= (m2D_e_LUT<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y)) == ref);
			ok &= (m2D_e_magicbits<uint64_t, uint32_t>(static_cast<uint32_t>(x), static_cast<uint32_t>(y)) == ref);
			ok &= (morton2D_64_encode(static_cast<uint_fast32_t>(x), static_cast<uint_fast32_t>(y)) == ref);
			uint32_t dx = 0, dy = 0;
			m2D_d_magicbits<uint64_t, uint32_t>(ref, dx, dy);
			ok &= (dx == x && dy == y);
			uint_fast32_t fx = 0, fy = 0;
			morton2D_64_decode(ref, fx, fy);
			ok &= (fx == x && fy == y);
		}
	}
	const uint16_t patterns2D32[] = { 0U, 1U, 0xFFFFU, 0x5555U, 0xAAAAU, 0xFF00U, 0x00FFU, 0x8001U };
	for (uint16_t x : patterns2D32) {
		for (uint16_t y : patterns2D32) {
			uint32_t ref = static_cast<uint32_t>(control_encode(static_cast<uint64_t>(x), static_cast<uint64_t>(y)));
			ok &= (m2D_e_sLUT<uint32_t, uint16_t>(x, y) == ref);
			ok &= (m2D_e_LUT<uint32_t, uint16_t>(x, y) == ref);
			ok &= (m2D_e_magicbits<uint32_t, uint16_t>(x, y) == ref);
			uint16_t dx = 0, dy = 0;
			m2D_d_magicbits<uint32_t, uint16_t>(ref, dx, dy);
			ok &= (dx == x && dy == y);
		}
	}
	ok ? printPassed() : printFailed();
	return ok;
}

void printFunctionStats() {
	printf("Registered 3D encoders: %zu (64-bit) %zu (32-bit) \n", f3D_64_encode.size(), f3D_32_encode.size());
	printf("Registered 3D decoders: %zu (64-bit) %zu (32-bit) \n", f3D_64_decode.size(), f3D_32_decode.size());
	printf("Registered 2D encoders: %zu (64-bit) %zu (32-bit) \n", f2D_64_encode.size(), f2D_32_encode.size());
	printf("Registered 2D decoders: %zu (64-bit) %zu (32-bit) \n", f2D_64_decode.size(), f2D_32_decode.size());
}

int main(int argc, char *argv[]) {

	// TODO: fix the mess that is the times, average runs, etc ... parameter settings
	times = 1;
	parseProgramParameters(argc, argv);
	printHeader();

	// register functions
	registerFunctions();
	printFunctionStats();

	// CORRECTNESS TESTS
	bool correct = true;
	cout << "++ Checking 3D methods for correctness" << endl;
	correct = correct && check3D_EncodeDecodeMatch<uint_fast64_t, uint_fast32_t, 64>(f3D_64_encode, f3D_64_decode, times);
	correct = correct && check3D_EncodeDecodeMatch<uint_fast32_t, uint_fast16_t, 32>(f3D_32_encode, f3D_32_decode, times);
	correct = correct && check3D_EncodeCorrectness<uint_fast64_t, uint_fast32_t, 64>(f3D_64_encode);
	correct = correct && check3D_EncodeCorrectness<uint_fast32_t, uint_fast16_t, 32>(f3D_32_encode);
	correct = correct && check3D_DecodeCorrectness<uint_fast64_t, uint_fast32_t, 64>(f3D_64_decode);
	correct = correct && check3D_DecodeCorrectness<uint_fast32_t, uint_fast16_t, 32>(f3D_32_decode);

	cout << "++ Checking 2D methods for correctness" << endl;
	correct = correct && check2D_EncodeDecodeMatch<uint_fast64_t, uint_fast32_t, 64>(f2D_64_encode, f2D_64_decode, times);
	correct = correct && check2D_EncodeDecodeMatch<uint_fast32_t, uint_fast16_t, 32>(f2D_32_encode, f2D_32_decode, times);
	correct = correct && check2D_EncodeCorrectness<uint_fast64_t, uint_fast32_t, 64>(f2D_64_encode);
	correct = correct && check2D_EncodeCorrectness<uint_fast32_t, uint_fast16_t, 32>(f2D_32_encode);
	correct = correct && check2D_DecodeCorrectness<uint_fast64_t, uint_fast32_t, 64>(f2D_64_decode);
	correct = correct && check2D_DecodeCorrectness<uint_fast32_t, uint_fast16_t, 32>(f2D_32_decode);
	correct = correct && checkFixedWidthAndEdgeCases();
	if (!correct) {
		cout << "++ ERROR: One of the correctness tests failed." << endl;
		exit(1);
	}
	
	// PERFORMANCE TESTS
	cout << "++ Running each performance test " << times << " times and averaging results" << endl;
	for (int i = 64; i <= MAXRUNSIZE; i = i * 2){
		CURRENT_TEST_MAX = i;
		total = CURRENT_TEST_MAX * CURRENT_TEST_MAX;
		test_2D_performance(&f2D_64_encode, &f2D_32_encode, &f2D_64_decode, &f2D_32_decode);
		total = CURRENT_TEST_MAX * CURRENT_TEST_MAX * CURRENT_TEST_MAX;
		test_3D_performance(&f3D_64_encode, &f3D_32_encode, &f3D_64_decode, &f3D_32_decode);
		printRunningSums();
	}

	cout << "++ Stopped because we were instructed only to run tests until we hit " << MAXRUNSIZE << "^3 codes" << endl;
}
