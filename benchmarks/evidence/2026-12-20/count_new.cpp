// GNU ld --wrap: requests from linked objects to the ordinary C++ new/new[].
#include <cstddef>
#include <cstdint>
static std::uint64_t calls, bytes;
extern "C" void* __real__Znwm(std::size_t);
extern "C" void* __real__Znam(std::size_t);
extern "C" void* __wrap__Znwm(std::size_t n) {
    ++calls; bytes += n; return __real__Znwm(n);
}
extern "C" void* __wrap__Znam(std::size_t n) {
    ++calls; bytes += n; return __real__Znam(n);
}
extern "C" std::uint64_t countedCalls() { return calls; }
extern "C" std::uint64_t countedBytes() { return bytes; }
