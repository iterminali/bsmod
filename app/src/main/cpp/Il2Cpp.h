#pragma once
#include <cstdint>
#include <cstddef>

namespace Il2Cpp {
    bool Init();                       // resolve exports from libil2cpp.so
    void* DomainGet();
    void* ThreadAttach(void* domain);
    uintptr_t ImageBase();             // libil2cpp.so base
    void* ResolveRva(uintptr_t rva);   // base + rva, or nullptr if rva==0
}
