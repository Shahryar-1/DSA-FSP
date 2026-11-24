#ifndef TRAFFICMIND_TEST_HELPER_H
#define TRAFFICMIND_TEST_HELPER_H
#include <iostream>
class TestResults {
private:
    int passed;
    int failed;
public:
    TestResults();
    void check(bool condition, const char* description);
    int finish() const;
};
#endif
