/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef TEST_UTILS_HH
#define TEST_UTILS_HH

#include <iostream>
#include <stdexcept>
#include <string>

#define TEST_ASSERT(condition) \
    if (!(condition)) { \
        throw std::runtime_error(std::string("Assertion failed: ") + #condition); \
    }

#define RUN_TEST(test_name, failed_count) \
    std::cout << "-> " << #test_name << "... " << std::flush; \
    try { \
        test_name(); \
        std::cout << "Passed" << std::endl; \
    } catch (const std::exception& e) { \
        std::cout << "FAILED" << std::endl; \
        std::cerr << "  Error: " << e.what() << std::endl; \
        failed_count++; \
    } catch (...) { \
        std::cout << "FAILED" << std::endl; \
        std::cerr << "  Error: Unknown exception" << std::endl; \
        failed_count++; \
    }

#endif // TEST_UTILS_HH
