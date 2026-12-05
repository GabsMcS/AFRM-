// run_tests.cpp - runner for the portable test build (see CppUnitTest.h)
#include AFRM_TEST_SOURCE
int main()
{
    using namespace Microsoft::VisualStudio::CppUnitTestFramework;
    int fails = 0;
    for (auto& e : registry()) {
        try { e.fn(); std::printf("PASS  %s\n", e.name.c_str()); }
        catch (const Failure& f) { ++fails; std::printf("FAIL  %s : %ls\n", e.name.c_str(), f.msg.c_str()); }
    }
    std::printf("%zu tests, %d failed\n", registry().size(), fails);
    return fails ? 1 : 0;
}
