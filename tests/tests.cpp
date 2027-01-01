#include "INCLUDE.h"
#include "TESTS.h"

int main() {
    START_MAIN;

    testString(passedCount, failedCount);
    
    testStaticBoundedBuffer(passedCount, failedCount);
    testBoundedBuffer(passedCount, failedCount);

    END_MAIN;
}
