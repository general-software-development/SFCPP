#define HIDE_DEBUG

#include <cstdlib>
#include <sfcpp/datastruct/string.hpp>
#include <iostream>
#include <cstring>
#include <TESTS.h>

void testString(uint64_t& passedCount, uint64_t& failedCount) {
    TEST(Datastruct, String, EmptyConstruction,
    {
        sf::String s("");
        char* cstring = s.toCString();
        EXPECT_STREQ(cstring, "");
        free(cstring);
    });

    TEST(Datastruct, String, HelloWorldConstruction,
    {
        sf::String s("Hello, world!");
        char* cstring = s.toCString();
        PRINTF_DEBUG("Hello world CString returned (%p): %s", cstring, cstring);
        EXPECT_STREQ(cstring, "Hello, world!");
        free(cstring);
    });

    TEST(Datastruct, String, EmptyAssignment,
    {
        sf::String s("Non-empty string");

        s = "";
        char* cstr = s.toCString();

        EXPECT_STREQ(cstr, "");
        free(cstr);
    });

    TEST(Datastruct, String, HelloWorldAssignment,
    {
        sf::String s("");

        s = "Hello, world!";
        char* cstr = s.toCString();

        EXPECT_STREQ(cstr, "Hello, world!");
        free(cstr);
    });

    TEST(Datastruct, String, SharedStorage, {
        sf::String a("Hello");
        sf::String b = a;

        auto cstr_a_1 = a.toCharStream();
        auto cstr_b_1 = b.toCharStream();

        EXPECT_STREQ(cstr_a_1.get_data(), cstr_b_1.get_data());

        // mutate first character here ...
        // i forgot i didnt implement assignments yet
    });
}
