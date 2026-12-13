#pragma once

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <io.h>
#include <fcntl.h>


int scanTemp();

// Turns a byte count into text like "12.34 MB" (defined in scanTemp.cpp).
std::wstring formatSize(std::uintmax_t bytes);