#include "TestHelper.h"
TestResults::TestResults() : passed(0), failed(0) {}
void TestResults::check(bool condition, const char* description) {
    std::cout << (condition ? "PASS: " : "FAIL: ") << description << '\n';
    if (condition) { ++passed; } else { ++failed; }
}
int TestResults::finish() const {
    std::cout << "Results: " << passed << " passed, " << failed << " failed\n";
    return failed;
}
