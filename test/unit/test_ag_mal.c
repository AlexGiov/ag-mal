// --------------------------------------------------------------------------------------------------------------------
/// \file main.c
///
/// \brief Memory Abstraction Layer (MAL) Unit Tests.
///
/// $Id: main.c 2243326 2022-07-04 13:09:54Z hellwigj $
///
/// Copyright (c) 2020, ASK Industries GmbH, Niederwinkling.
/// All Rights Reserved.
// --------------------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------------------
//	Includes
// --------------------------------------------------------------------------------------------------------------------

#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ag_mal.h"
#include "cmocka.h"

// --------------------------------------------------------------------------------------------------------------------
//	Local Definitions
// --------------------------------------------------------------------------------------------------------------------

#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"

#define TEST_ALLOC_SIZE_SMALL 64
#define TEST_ALLOC_SIZE_MEDIUM 1024
#define TEST_ALLOC_SIZE_LARGE 8192

// --------------------------------------------------------------------------------------------------------------------
//	Local Variables
// --------------------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------------------
//	Local Function Prototypes
// --------------------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------------------
//	Global Variables
// --------------------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------------------
//	Functions
// --------------------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------------------
/// \brief Setup function for MAL tests.
///
/// Initializes the Memory Abstraction Layer before each test case. This ensures each test starts
/// with a clean MAL state and proper initialization.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static int MAL_Test_Setup(void** state) {
	ag_mal_result_t result = ag_mal_init();
	assert_int_equal(result, AG_MAL_OK);
	return 0;
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Teardown function for MAL tests.
///
/// Deinitializes the Memory Abstraction Layer after each test case. This ensures proper cleanup
/// and verifies that no memory leaks occurred during the test.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static int MAL_Test_Teardown(void** state) {
	// Check for memory leaks before deinitializing
	size_t leaks = ag_mal_check_leaks();
	if (leaks > 0) {
		ag_mal_print_report();
		fail_msg("Memory leaks detected: %lu active allocations", (unsigned long)leaks);
	}

	ag_mal_result_t result = ag_mal_deinit();
	assert_int_equal(result, AG_MAL_OK);
	return 0;
}

// ====================================================================================================================
//  BASIC ALLOCATION TESTS
// ====================================================================================================================

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test basic memory allocation and deallocation.
///
/// Tests that basic malloc/free operations work correctly with various sizes.
/// Verifies that allocated memory is valid and can be written to and read from.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Basic_Alloc_Free(void** state) {
	// Test small allocation
	void* ptr1 = ag_mal_alloc(TEST_ALLOC_SIZE_SMALL);
	assert_non_null(ptr1);

	// Write to allocated memory
	memset(ptr1, 0xAA, TEST_ALLOC_SIZE_SMALL);

	// Verify memory content
	for (size_t i = 0; i < TEST_ALLOC_SIZE_SMALL; i++) {
		assert_int_equal(((uint8_t*)ptr1)[i], 0xAA);
	}

	// Free memory
	ag_mal_result_t result = ag_mal_free(ptr1);
	assert_int_equal(result, AG_MAL_OK);

	// Test medium allocation
	void* ptr2 = ag_mal_alloc(TEST_ALLOC_SIZE_MEDIUM);
	assert_non_null(ptr2);
	ag_mal_free(ptr2);

	// Test large allocation
	void* ptr3 = ag_mal_alloc(TEST_ALLOC_SIZE_LARGE);
	assert_non_null(ptr3);
	ag_mal_free(ptr3);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test allocation with zero size.
///
/// Verifies that requesting zero bytes returns NULL as expected and doesn't cause any issues.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Alloc_Zero_Size(void** state) {
	void* ptr = ag_mal_alloc(0);
	assert_null(ptr);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test freeing NULL pointer.
///
/// Verifies that freeing a NULL pointer is handled gracefully without errors.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Free_Null_Pointer(void** state) {
	ag_mal_result_t result = ag_mal_free(NULL);
	assert_int_equal(result, AG_MAL_ERROR_NULL_POINTER);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test calloc functionality.
///
/// Tests that calloc allocates memory and initializes it to zero.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Calloc(void** state) {
	size_t num_elements = 10;
	size_t element_size = sizeof(uint32_t);

	uint32_t* ptr = (uint32_t*)ag_mal_calloc(num_elements, element_size);
	assert_non_null(ptr);

	// Verify all elements are zero-initialized
	for (size_t i = 0; i < num_elements; i++) {
		assert_int_equal(ptr[i], 0);
	}

	ag_mal_free(ptr);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test realloc functionality.
///
/// Tests memory reallocation with different scenarios: growing, shrinking, and edge cases.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Realloc(void** state) {
	// Initial allocation
	size_t initial_size = 64;
	char* ptr = (char*)ag_mal_alloc(initial_size);
	assert_non_null(ptr);

	// Fill with pattern
	for (size_t i = 0; i < initial_size; i++) {
		ptr[i] = (char)(i & 0xFF);
	}

	// Grow memory
	size_t new_size = 128;
	ptr = (char*)ag_mal_realloc(ptr, new_size);
	assert_non_null(ptr);

	// Verify original data is preserved
	for (size_t i = 0; i < initial_size; i++) {
		assert_int_equal(ptr[i], (char)(i & 0xFF));
	}

	// Shrink memory
	new_size = 32;
	ptr = (char*)ag_mal_realloc(ptr, new_size);
	assert_non_null(ptr);

	// Verify data is preserved up to new size
	for (size_t i = 0; i < new_size; i++) {
		assert_int_equal(ptr[i], (char)(i & 0xFF));
	}

	// Realloc to zero (should free)
	ptr = (char*)ag_mal_realloc(ptr, 0);
	assert_null(ptr);

	// Realloc from NULL (should act like malloc)
	ptr = (char*)ag_mal_realloc(NULL, 64);
	assert_non_null(ptr);
	ag_mal_free(ptr);
}

// ====================================================================================================================
//  MEMORY TRACKING AND STATISTICS TESTS
// ====================================================================================================================

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test memory statistics tracking.
///
/// Verifies that the MAL correctly tracks allocation statistics including total allocated memory,
/// peak usage, and allocation counts.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Statistics_Tracking(void** state) {
	ag_mal_stats_t stats;

	// Get initial stats
	ag_mal_result_t result = ag_mal_get_stats(&stats);
	assert_int_equal(result, AG_MAL_OK);

	size_t initial_total = stats.total_allocated;
	size_t initial_count = stats.num_allocations;
	size_t initial_total_allocs = stats.total_allocations;

	// Allocate some memory
	void* ptr1 = ag_mal_alloc(100);
	assert_non_null(ptr1);

	void* ptr2 = ag_mal_alloc(200);
	assert_non_null(ptr2);

	// Check stats after allocations
	result = ag_mal_get_stats(&stats);
	assert_int_equal(result, AG_MAL_OK);

	assert_int_equal(stats.total_allocated, initial_total + 300);
	assert_int_equal(stats.num_allocations, initial_count + 2);
	assert_int_equal(stats.total_allocations, initial_total_allocs + 2);
	assert_true(stats.peak_allocated >= stats.total_allocated);

	// Free one allocation
	ag_mal_free(ptr1);

	// Check stats after free
	result = ag_mal_get_stats(&stats);
	assert_int_equal(result, AG_MAL_OK);

	assert_int_equal(stats.total_allocated, initial_total + 200);
	assert_int_equal(stats.num_allocations, initial_count + 1);
	assert_int_equal(stats.total_deallocations, 1);

	// Free remaining allocation
	ag_mal_free(ptr2);

	// Check final stats
	result = ag_mal_get_stats(&stats);
	assert_int_equal(result, AG_MAL_OK);

	assert_int_equal(stats.total_allocated, initial_total);
	assert_int_equal(stats.num_allocations, initial_count);
	assert_int_equal(stats.total_deallocations, 2);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test memory leak detection.
///
/// Verifies that the MAL can detect memory leaks by tracking active allocations.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Leak_Detection(void** state) {
	// Should start with no leaks
	size_t leaks = ag_mal_check_leaks();
	assert_int_equal(leaks, 0);

	// Allocate some memory
	void* ptr1 = ag_mal_alloc(64);
	void* ptr2 = ag_mal_alloc(128);
	void* ptr3 = ag_mal_alloc(256);

	assert_non_null(ptr1);
	assert_non_null(ptr2);
	assert_non_null(ptr3);

	// Should detect 3 leaks
	leaks = ag_mal_check_leaks();
	assert_int_equal(leaks, 3);

	// Free some memory
	ag_mal_free(ptr1);
	ag_mal_free(ptr2);

	// Should detect 1 leak
	leaks = ag_mal_check_leaks();
	assert_int_equal(leaks, 1);

	// Free remaining memory
	ag_mal_free(ptr3);

	// Should detect no leaks
	leaks = ag_mal_check_leaks();
	assert_int_equal(leaks, 0);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test peak memory usage tracking.
///
/// Verifies that the MAL correctly tracks peak memory usage.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Peak_Usage_Tracking(void** state) {
	ag_mal_stats_t stats;

	// Get initial peak
	ag_mal_get_stats(&stats);
	size_t initial_peak = stats.peak_allocated;

	// Allocate memory to create new peak
	void* ptr1 = ag_mal_alloc(1000);
	void* ptr2 = ag_mal_alloc(2000);

	ag_mal_get_stats(&stats);
	size_t peak_after_alloc = stats.peak_allocated;
	assert_true(peak_after_alloc >= initial_peak + 3000);

	// Free first allocation
	ag_mal_free(ptr1);

	// Peak should remain the same
	ag_mal_get_stats(&stats);
	assert_int_equal(stats.peak_allocated, peak_after_alloc);

	// Allocate even more memory
	void* ptr3 = ag_mal_alloc(5000);

	ag_mal_get_stats(&stats);
	assert_true(stats.peak_allocated >= peak_after_alloc);

	ag_mal_free(ptr2);
	ag_mal_free(ptr3);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test statistics with NULL pointer parameter.
///
/// Verifies proper error handling when NULL pointer is passed to statistics function.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Stats_Null_Parameter(void** state) {
	ag_mal_result_t result = ag_mal_get_stats(NULL);
	assert_int_equal(result, AG_MAL_ERROR_NULL_POINTER);
}

// ====================================================================================================================
//  BOUNDS CHECKING AND VALIDATION TESTS
// ====================================================================================================================

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test memory validation functionality.
///
/// Verifies that the MAL can validate all tracked allocations for corruption.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Memory_Validation(void** state) {
	// Allocate some memory blocks
	void* ptr1 = ag_mal_alloc(100);
	void* ptr2 = ag_mal_alloc(200);
	void* ptr3 = ag_mal_alloc(300);

	assert_non_null(ptr1);
	assert_non_null(ptr2);
	assert_non_null(ptr3);

	// Write some data to the allocated blocks
	memset(ptr1, 0x11, 100);
	memset(ptr2, 0x22, 200);
	memset(ptr3, 0x33, 300);

	// Validate all allocations - should pass
	ag_mal_result_t result = ag_mal_validate_all();
	assert_int_equal(result, AG_MAL_OK);

	// Clean up
	ag_mal_free(ptr1);
	ag_mal_free(ptr2);
	ag_mal_free(ptr3);

	// Validate after cleanup - should still pass
	result = ag_mal_validate_all();
	assert_int_equal(result, AG_MAL_OK);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test double free detection.
///
/// Verifies that the MAL can detect attempts to free the same memory twice.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Double_Free_Detection(void** state) {
	void* ptr = ag_mal_alloc(64);
	assert_non_null(ptr);

	// First free should succeed
	ag_mal_result_t result = ag_mal_free(ptr);
	assert_int_equal(result, AG_MAL_OK);

	// Second free should fail
	result = ag_mal_free(ptr);
	assert_int_equal(result, AG_MAL_ERROR_NOT_FOUND);
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test freeing invalid pointer.
///
/// Verifies that the MAL can detect attempts to free a pointer that was not allocated by it.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Free_Invalid_Pointer(void** state) {
	char stack_buffer[64];

	// Try to free stack memory - should fail
	ag_mal_result_t result = ag_mal_free(stack_buffer);
	assert_int_equal(result, AG_MAL_ERROR_NOT_FOUND);

	// Try to free standard malloc memory - should fail
	void* std_ptr = malloc(64);
	result = ag_mal_free(std_ptr);
	assert_int_equal(result, AG_MAL_ERROR_NOT_FOUND);

	free(std_ptr);	// Clean up standard allocation
}

// ====================================================================================================================
//  INITIALIZATION AND CLEANUP TESTS
// ====================================================================================================================

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test MAL initialization and deinitialization.
///
/// Verifies that the MAL can be initialized and deinitialized multiple times correctly.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Init_Deinit(void** state) {
	// Deinitialize current instance (from setup)
	ag_mal_deinit();

	// Test multiple initializations
	ag_mal_result_t result = ag_mal_init();
	assert_int_equal(result, AG_MAL_OK);

	result = ag_mal_init();	 // Second init should also work
	assert_int_equal(result, AG_MAL_OK);

	// Test multiple deinitializations
	result = ag_mal_deinit();
	assert_int_equal(result, AG_MAL_OK);

	result = ag_mal_deinit();  // Second deinit should also work
	assert_int_equal(result, AG_MAL_OK);

	// Re-initialize for teardown
	ag_mal_init();
}

// ====================================================================================================================
//  STRESS AND EDGE CASE TESTS
// ====================================================================================================================

// --------------------------------------------------------------------------------------------------------------------
/// \brief Test multiple allocations and deallocations.
///
/// Performs stress testing with multiple allocations of various sizes to test MAL robustness.
///
/// \param state
/// This pointer is shared between setup, test case and teardown function to store user-defined data.
// --------------------------------------------------------------------------------------------------------------------
static void Test_MAL_Multiple_Allocations(void** state) {
	const size_t num_allocs = 50;
	void* ptrs[num_allocs];
	size_t sizes[num_allocs];

	// Allocate multiple blocks of different sizes
	for (size_t i = 0; i < num_allocs; i++) {
		sizes[i] = (i + 1) * 16;  // 16, 32, 48, ... bytes
		ptrs[i] = ag_mal_alloc(sizes[i]);
		assert_non_null(ptrs[i]);

		// Write pattern to verify integrity
		memset(ptrs[i], (int)(i & 0xFF), sizes[i]);
	}

	// Verify all allocations are tracked
	size_t leaks = ag_mal_check_leaks();
	assert_true(leaks >= num_allocs);

	// Verify data integrity
	for (size_t i = 0; i < num_allocs; i++) {
		uint8_t expected_pattern = (uint8_t)(i & 0xFF);
		for (size_t j = 0; j < sizes[i]; j++) {
			assert_int_equal(((uint8_t*)ptrs[i])[j], expected_pattern);
		}
	}

	// Free every other allocation first
	for (size_t i = 0; i < num_allocs; i += 2) {
		ag_mal_result_t result = ag_mal_free(ptrs[i]);
		assert_int_equal(result, AG_MAL_OK);
		ptrs[i] = NULL;
	}

	// Verify remaining allocations still have correct data
	for (size_t i = 1; i < num_allocs; i += 2) {
		uint8_t expected_pattern = (uint8_t)(i & 0xFF);
		for (size_t j = 0; j < sizes[i]; j++) {
			assert_int_equal(((uint8_t*)ptrs[i])[j], expected_pattern);
		}
	}

	// Free remaining allocations
	for (size_t i = 1; i < num_allocs; i += 2) {
		ag_mal_result_t result = ag_mal_free(ptrs[i]);
		assert_int_equal(result, AG_MAL_OK);
	}
}

// --------------------------------------------------------------------------------------------------------------------
/// \brief The main function of the unit test responsible for setting up CMocka and executing all MAL test cases.
///
/// This function runs a comprehensive test suite for the Memory Abstraction Layer including:
/// - Basic allocation and deallocation tests
/// - Memory tracking and statistics tests
/// - Bounds checking and validation tests
/// - Initialization and cleanup tests
/// - Stress tests with multiple allocations
///
/// \param argc
/// The number of arguments passed to the program.
/// \param argv
/// Array of strings with each string being one of the arguments that was passed to the program.
/// \return
/// 0 on success, or the number of failed tests.
// --------------------------------------------------------------------------------------------------------------------
int main(int argc, const char* argv[]) {
	const struct CMUnitTest tests[] = {
		// Basic allocation tests
		cmocka_unit_test_setup_teardown(Test_MAL_Basic_Alloc_Free, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Alloc_Zero_Size, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Free_Null_Pointer, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Calloc, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Realloc, MAL_Test_Setup, MAL_Test_Teardown),

		// Memory tracking and statistics tests
		cmocka_unit_test_setup_teardown(Test_MAL_Statistics_Tracking, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Leak_Detection, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Peak_Usage_Tracking, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Stats_Null_Parameter, MAL_Test_Setup, MAL_Test_Teardown),

		// Bounds checking and validation tests
		cmocka_unit_test_setup_teardown(Test_MAL_Memory_Validation, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Double_Free_Detection, MAL_Test_Setup, MAL_Test_Teardown),
		cmocka_unit_test_setup_teardown(Test_MAL_Free_Invalid_Pointer, MAL_Test_Setup, MAL_Test_Teardown),

		// Initialization and cleanup tests
		cmocka_unit_test(Test_MAL_Init_Deinit),

		// Stress and edge case tests
		cmocka_unit_test_setup_teardown(Test_MAL_Multiple_Allocations, MAL_Test_Setup, MAL_Test_Teardown),
	};

	printf("\n");
	printf("=================================================================\n");
	printf("  Memory Abstraction Layer (MAL) Unit Test Suite\n");
	printf("=================================================================\n");
	printf("  Backend: %s\n",
#if AG_MAL_BACKEND == AG_MAL_BACKEND_FREERTOS
		   "FreeRTOS"
#else
		   "Standard C"
#endif
	);
	printf("  Features: Tracking=%s, Statistics=%s, Thread-Safe=%s, Bounds-Check=%s\n",
		   AG_MAL_ENABLE_TRACKING ? "ON" : "OFF", AG_MAL_ENABLE_STATISTICS ? "ON" : "OFF",
		   AG_MAL_ENABLE_THREAD_SAFE ? "ON" : "OFF", AG_MAL_ENABLE_BOUNDS_CHECK ? "ON" : "OFF");
	printf("=================================================================\n");
	printf("\n");

	int result = cmocka_run_group_tests(tests, NULL, NULL);

	if (result == 0) {
		printf("\n");
		printf("=================================================================\n");
		printf("  All MAL tests PASSED! ?\n");
		printf("=================================================================\n");
	} else {
		printf("\n");
		printf("=================================================================\n");
		printf("  %d MAL test(s) FAILED! ?\n", result);
		printf("=================================================================\n");
	}

	return result;
}
