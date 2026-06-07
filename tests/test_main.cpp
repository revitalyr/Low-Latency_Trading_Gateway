#include <boost/ut.hpp>
#include <iostream>
#include "constants/string_constants.h"

int main() {
    using namespace boost::ut;
        
    std::cout << STR_TEST_SUITE_HEADER << std::endl;
    
    auto result = cfg<>.run();
    
    std::cout << STR_TEST_SUITE_FOOTER << std::endl;
    
    return result;
}
