#pragma once
// Standalone tests only: no fmt dependency. Any warning/error fails the test.
#include <cstdlib>
#define LOG_ERROR(...) std::abort()
#define LOG_INFO(...) ((void)0)
