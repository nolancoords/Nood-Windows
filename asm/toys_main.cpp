#include <cstdio>

extern "C" unsigned long long read_tsc();
extern "C" void cpu_vendor(char out[13]);

int main() {
    char vendor[13];
    cpu_vendor(vendor);
    const auto a = read_tsc();
    const auto b = read_tsc();
    std::printf("CPU: %s\nback-to-back rdtsc: %llu ticks\n", vendor, b - a);
}
