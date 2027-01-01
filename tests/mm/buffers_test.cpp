#include <sfcpp/mm/buffers.hpp>
#include <TESTS.h>

class BasicClass {
    public:
    int data = 0x23f;
};

void testStaticBoundedBuffer(TEST_ENTRYPOINT_ARGS) {
    TEST(MemoryManagement, static_bounded_buffer, BasicConstruction, {
        mem::static_bounded_buffer<16, int> a;
    });

    TEST(MemoryManagement, static_bounded_buffer, InitOnConstruct, {
        mem::static_bounded_buffer<16, int> a;

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(a[i], 0);
        }
    });

    TEST(MemoryManagement, static_bounded_buffer, RAIIOnConstruct, {
        mem::static_bounded_buffer<16, BasicClass> a;

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(a[i].data, 0x23f);
        }
    });

    TEST(MemoryManagement, static_bounded_buffer, Copy, {
        mem::static_bounded_buffer<16, BasicClass> a;
        mem::static_bounded_buffer<16, BasicClass> b = a.copy();

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(b[i].data, a[i].data);
        }
    });

    TEST(MemoryManagement, static_bounded_buffer, CompileInBoundsAccess, {
        mem::static_bounded_buffer<8, int> a;

        EXPECT_EQ(a.at<1>(), 0);
    });

    TEST(MemoryManagement, static_bounded_buffer, InBoundsAccess, {
        mem::static_bounded_buffer<8, int> a;

        EXPECT_EQ(a[1], 0);
    });

    TEST(MemoryManagement, static_bounded_buffer, AssignmentCopy, {
        mem::static_bounded_buffer<16, BasicClass> a;
        mem::static_bounded_buffer<16, BasicClass> b;
        b = a;

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(b[i].data, a[i].data);
        }
    });

    TEST(MemoryManagement, static_bounded_buffer, ConstructorCopy, {
        mem::static_bounded_buffer<16, BasicClass> a;
        mem::static_bounded_buffer<16, BasicClass> b(a.copy());

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(b[i].data, a[i].data);
        }
    });

    TEST(MemoryManagement, static_bounded_buffer, GetSize, {
        struct test {
            uint16_t a;
            uint8_t b;
        };
        mem::static_bounded_buffer<189, test> a;
        EXPECT_EQ(a.get_size(), 189);
    });
}

void testBoundedBuffer(TEST_ENTRYPOINT_ARGS) {
    TEST(MemoryManagement, bounded_buffer, BasicConstruction, {
        mem::bounded_buffer<int> a(8);
    });

    TEST(MemoryManagement, bounded_buffer, LargeBuffer, {
        mem::bounded_buffer<uint64_t> a(4096);
    });

    TEST(MemoryManagement, bounded_buffer, InitOnConstruct, {
        mem::bounded_buffer<unsigned int> a(16);

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(a[i], 0, "Failed at index %i with value %u", i, a[i]);
        }
    });

    TEST(MemoryManagement, bounded_buffer, RAIIOnConstruct, {
        mem::bounded_buffer<BasicClass> a(16);

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(a[i].data, 0x23f);
        }
    });

    TEST(MemoryManagement, bounded_buffer, Copy, {
        mem::bounded_buffer<BasicClass> a(16);
        mem::bounded_buffer<BasicClass> b(a.get_size(), a.get_data());

        for (int i = 0; i < 16; i++) {
            EXPECT_EQ(b[i].data, a[i].data);
        }
    });

    TEST(MemoryManagement, bounded_buffer, InBoundsAccess, {
        mem::bounded_buffer<unsigned int> a(16);

        EXPECT_EQ(a[1], 0, "Failed with value %u", a[1]);
    });
}
