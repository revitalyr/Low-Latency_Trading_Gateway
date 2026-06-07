#include <boost/ut.hpp>
#include <iostream>

using namespace boost::ut;

suite performance_tests = [] {
    std::cout << "[SUITE] Performance Tests\n";
    skip / "Benchmark placeholder"_test = [] {
        std::cout << "[TEST] Benchmark placeholder (skipped)...\n";
        // Тесты производительности обычно помечаются тегами или пропускаются в обычных unit-прогонах.
        // Здесь можно использовать std::chrono для замеров.
        expect(true);
    };
};