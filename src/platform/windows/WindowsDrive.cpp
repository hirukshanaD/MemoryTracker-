#include <windows.h>
#include <iostream>
#include <cstdint>
#include <vector>
#include <string>
struct DiskInfo{
    std::wstring label;
    std::wstring fs;
    std::uint64_t total;
    std::uint64_t free;
    std::wstring root;
    UINT type;
};

std::vector<DiskInfo> DisksDetails(){
        std::vector<DiskInfo> disks;
        DWORD mask = GetLogicalDrives();
        for (int i=0; i<26; i++){
            if(!(mask & (1u << i))) continue;

            wchar_t root[] = { wchar_t(L'A'+i),L':',L'\\',0 };
            UINT type = GetDriveTypeW(root);

            wchar_t label[MAX_PATH]{}, fs[MAX_PATH]{};
            DWORD serial = 0;

            GetVolumeInformationW(root,label,MAX_PATH,&serial,nullptr,nullptr,fs,MAX_PATH);

            ULARGE_INTEGER freeToCaller{}, total{}, totalFree{};
            GetDiskFreeSpaceExW(root, &freeToCaller, &total, &totalFree);
            DiskInfo outputInfo;
            outputInfo.total = total.QuadPart / (1024ULL * 1024 * 1024);
            outputInfo.free = totalFree.QuadPart / (1024ULL * 1024 * 1024);
            outputInfo.fs=fs;
            outputInfo.label=label;
            outputInfo.root = root;
            outputInfo.type = type;
            disks.push_back(outputInfo);
        }
        return disks;
}
