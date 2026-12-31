// Shared test macro and counters (defined in test_main.cpp).
#pragma once
#include <cstdio>

extern int failures, checks;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
