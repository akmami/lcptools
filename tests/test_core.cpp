#include "core.h"
#include "lps.h"
#include <cassert>
#include <string>
#include <iostream>


inline void log(const std::string &message) {
	std::cout << message << std::endl;
}

// stack storage for a handful of cores, viewed through a struct lps
#define TEST_CAPACITY 8

struct test_cores {
#if LCP_POS_BITS != 0
	lcp_pos starts[TEST_CAPACITY];
	lcp_pos ends[TEST_CAPACITY];
#endif
	uint64_t bit_reps[TEST_CAPACITY];
#if LCP_LABEL_BITS != 0
	lcp_label labels[TEST_CAPACITY];
#endif
	ubit_size bit_sizes[TEST_CAPACITY];
	struct lps view;
};

static void init_test_cores(struct test_cores *tc) {
	tc->view.level = 1;
	tc->view.size = TEST_CAPACITY;
#if LCP_POS_BITS != 0
	tc->view.starts = tc->starts;
	tc->view.ends = tc->ends;
#endif
	tc->view.bit_reps = tc->bit_reps;
#if LCP_LABEL_BITS != 0
	tc->view.labels = tc->labels;
#endif
	tc->view.bit_sizes = tc->bit_sizes;
}

void test_core_constructors() {

	struct test_cores tc;
	init_test_cores(&tc);
	struct lps *cores = &tc.view;

    init_core4(cores, 0, 4, 0b1111, 2, 0, 10); // 1111 in binary

	assert(LPS_BIT_SIZE(cores, 0) == 4 && "Label length should be 4");
	assert(LPS_BIT_REP(cores, 0) == 0b1111 && "Label should be 0b1111");
#if LCP_LABEL_BITS != 0
	assert(LPS_LABEL(cores, 0) == 2 && "Core label should be 2");
#endif
#if LCP_POS_BITS != 0
	assert(LPS_START(cores, 0) == 0 && "Start should be 0");
	assert(LPS_END(cores, 0) == 10 && "End should be 10");
#endif

	log("...  test_core_constructors passed!");
}

#if !LCP_ALPHABET_PROTEIN

void test_core_compress() {

	struct test_cores tc;
	init_test_cores(&tc);
	struct lps *cores = &tc.view;

    init_core4(cores, 0, 3, (1ull << 63) | 0b01110001, 10, 0, 3); // 101 in binary
    init_core4(cores, 1, 3, (1ull << 63) | 0b10100001, 11, 0, 3); // 111 in binary

    core_compress_level1(cores, 1, cores, 0);

	// expected result after compressing 101 and 111 is 10 (binary) => 2 in decimal
	assert(LPS_BIT_REP(cores, 0) == 0b1001 && "Compressed core's label should be 0b1001");
	assert(LPS_BIT_SIZE(cores, 0) == 4 && "Compressed core's label length should be 4");
#if LCP_LABEL_BITS != 0
	assert(LPS_LABEL(cores, 0) == 10 && "Core's label should be 10");
#endif

    init_core4(cores, 2, 3, 0b101, 10, 0, 3); // 101 in binary
    init_core4(cores, 3, 3, 0b111, 11, 0, 3); // 111 in binary

    core_compress_upper(cores, 3, cores, 2);

	// expected result after compressing 101 and 111 is 10 (binary) => 2 in decimal
	assert(LPS_BIT_REP(cores, 2) == 0b10 && "Compressed core's label should be 0b10");
	assert(LPS_BIT_SIZE(cores, 2) == 2 && "Compressed core's label length should be 2");

    init_core4(cores, 4, 3, (1ull << 63) | 0b11100001, 10, 0, 3); // 101 in binary
    init_core4(cores, 5, 3, (1ull << 63) | 0b10110001, 11, 0, 3); // 111 in binary

    core_compress_level1(cores, 5, cores, 4);

	// expected result after compressing 101 and 111 is 10 (binary) => 2 in decimal
	assert(LPS_BIT_REP(cores, 4) == 0b1100 && "Compressed core's label should be 0b1110");
	assert(LPS_BIT_SIZE(cores, 4) == 4 && "Compressed core's label length should be 4");


	log("...  test_core_compress passed!");
}

#endif /* !LCP_ALPHABET_PROTEIN */

void test_core_operator_overloads() {

	struct test_cores tc;
	init_test_cores(&tc);
	struct lps *cores = &tc.view;

    init_core4(cores, 0, 4, 0b1010, 0, 0, 0); // 1010 in binary
    init_core4(cores, 1, 4, 0b1010, 1, 1, 0); // 1010 in binary
    init_core4(cores, 2, 3, 0b101, 2, 2, 0); // 101 in binary

	assert(core_eq(cores, 0, cores, 1) && "core1 should be equal to core2");
	assert(core_neq(cores, 0, cores, 2) && "core1 should not be equal to core3");
	assert(core_lt(cores, 2, cores, 0) && "core3 should be less than core1");
	assert(core_gt(cores, 0, cores, 2) && "core1 should be greater than core3");
	assert(core_geq(cores, 0, cores, 1) && "core1 should be greater than or equal to core2");
	assert(core_leq(cores, 2, cores, 0) && "core3 should be less than or equal to core1");

	log("...  test_core_operator_overloads passed!");
}

int main() {
	log("Running test_core...");

	test_core_constructors();
#if !LCP_ALPHABET_PROTEIN
	test_core_compress();
#endif
	test_core_operator_overloads();

	log("All tests in test_core completed successfully!");

	return 0;
}