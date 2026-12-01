# Nood for Windows (starter)

    core/          Plain C++20. Clock, rules, domains. No Windows or Qt.
      include/nood/  public headers
      src/           implementation
      tests/         tests with fake clocks
    service/       Runs as SYSTEM. The only part that enforces anything.
      src/enforce/   Edge policy, app control
    app/           Qt interface. Asks; never decides.
    ipc/           Messages between app and service.
    asm/           Optional x64 toys. Not part of the lock.
    firmware/      Later: dongle (startup code / signing loop could use assembly)
    experiments/   UEFI toy (entry stubs could use assembly). VM only.
    scripts/       install and recovery
    docs/          notes and test checklist

## Build

    cmake -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug

Add -DNOOD_APP=ON (needs Qt 6) or -DNOOD_ASM=ON (needs MSVC, x64).
For the development-only password escape and streak shortcut, also pass -DNOOD_DEV_TOOLS=ON.

Dependencies point one way: app -> ipc <- service -> core.
