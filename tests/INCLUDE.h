#include <cstdint>

#define TEST_EXPORT extern void
#define TEST_ENTRYPOINT_ARGS uint64_t& passedCount, uint64_t& failedCount

// Datastruct
    TEST_EXPORT testString(TEST_ENTRYPOINT_ARGS);

// mm
    TEST_EXPORT testStaticBoundedBuffer(TEST_ENTRYPOINT_ARGS);
    TEST_EXPORT testBoundedBuffer(TEST_ENTRYPOINT_ARGS);
