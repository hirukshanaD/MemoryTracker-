#pragma once


#include <iostream>


#include <string>
#include <vector>
#include <cstdint>
#include <windows.h>

struct DiskInfo {
    std::wstring label;
    std::wstring fs;
    std::uint64_t total = 0;
    std::uint64_t free = 0;
    std::wstring root;
    UINT type = DRIVE_UNKNOWN;
};

std::vector<DiskInfo> DisksDetails();