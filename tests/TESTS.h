// Our own testing framework, so as not to use GTest

#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <stdio.h>
#include <iostream>

#define ANSI_CLEAR_LINE      "\r\033[2K"
#define ANSI_GO_UP_ONE_LINE  "\033[1A"
#define ANSI_GREEN          "\033[32m"
#define ANSI_RED            "\033[31m"
#define ANSI_RESET          "\033[0m"
#define ANSI_SAVE_CURSOR    "\033[s"
#define ANSI_RESTORE_CURSOR "\033[u"

#define TEST(Subsystem, SuiteName, TestName, ...) do { \
    std::cout << ANSI_SAVE_CURSOR << "[/] " << #Subsystem << "::" << #SuiteName << " -- " << #TestName << std::endl;\
    void(*fn)(bool*, uint64_t*) = [](bool* failed, uint64_t* debugLines){ \
        *debugLines = 0; \
        __VA_ARGS__ \
        return; \
    }; \
    bool failed = false; \
    uint64_t debugLines = 0; \
    fn(&failed, &debugLines); \
    if (failed) { \
        std::cout << ANSI_RESTORE_CURSOR << ANSI_CLEAR_LINE; \
        std::cout << ANSI_CLEAR_LINE; \
        std::cout << ANSI_RED << "[-] " << #Subsystem << "::" << #SuiteName << " -- " << #TestName << "\t FAILED" << ANSI_RESET << std::endl; \
        failedCount++; \
    } else { \
        std::cout << ANSI_RESTORE_CURSOR << ANSI_CLEAR_LINE; \
        std::cout << ANSI_CLEAR_LINE; \
        std::cout << ANSI_GREEN << "[+] " << #Subsystem << "::" << #SuiteName << " -- " << #TestName << ANSI_RESET << std::endl; \
        passedCount++; \
    } \
    if (debugLines > 0) { \
        std::cout << "\033[" << debugLines << "B" << "\r" << std::flush; \
    } \
} while (0)

#define START_MAIN uint64_t passedCount = 0; \
                    uint64_t failedCount = 0;

#define END_MAIN do { \
    std::cout << "\n------------------\n" << std::endl; \
    if (failedCount != 0) { \
        std::cerr << ANSI_RED << failedCount << " tests failed. " << ANSI_RESET << passedCount << " tests passed." << ANSI_RESET << std::endl; \
        return 1; \
    } else { \
        std::cout << ANSI_GREEN << "No tests failed. " << passedCount << " tests passed." << ANSI_RESET << std::endl; \
    } \
} while (0)

#ifndef HIDE_DEBUG
#define PRINTF_DEBUG(...) do { \
    std::cout << "Debug: "; \
    printf(__VA_ARGS__); \
    std::cout << std::endl; \
    (*debugLines)++; \
} while (0);

#define COUT_DEBUG(...) do { \
    std::cout << "Debug: "; \
    std::cout << __VA_ARGS__; \
    std::cout << std::endl; \
    (*debugLines)++; \
} while (0);
#else
#define PRINTF_DEBUG(...) ;
#define COUT_DEBUG(...) ;
#endif

#define EXPECT(a, ...) do { \
    if (a == false) { \
        *failed = true; \
        __VA_OPT__(PRINTF_DEBUG(__VA_ARGS__);) \
    } \
} while (0)

#define EXPECT_STREQ(a, b, ...) do { \
    if (strcmp((const char*)a, (const char*)b) != 0) { \
        *failed = true; \
        __VA_OPT__(PRINTF_DEBUG(__VA_ARGS__);) \
    } \
} while (0)

#define EXPECT_EQ(a, b, ...) EXPECT(a == b __VA_OPT__(, __VA_ARGS__))
#define EXPECT_NEQ(a, b, ...) EXPECT(a != b __VA_OPT__(, __VA_ARGS__))

#define TEST_ENTRYPOINT_ARGS uint64_t& passedCount, uint64_t& failedCount
