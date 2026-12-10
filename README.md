# E_DX's Ultra Advanced System Discovery Tool

A small menu-driven tool that shows system details, network interfaces and connected USB devices.
The same tool is written in four languages, so pick whichever one you like.

> **Linux only.** Every version reads from `/proc`, `/sys` and `/etc/os-release`.

```
1. Display System Information   OS, host name, kernel, CPU, cores, memory, uptime
2. Display Network Information  interfaces, IPv4 and MAC addresses, traffic
3. Display USB Devices          name, maker, vendor and product IDs
4. Exit
```

## Rust (`rust/`)

No extra crates needed, only the standard library.

```bash
cd rust
cargo run --release
```

## C++ (`cpp/`)

Standard C++17 plus Linux system calls, no extra libraries.

```bash
cd cpp
cmake -B build && cmake --build build
./build/SystemDiscoveryTool
```

Or without CMake: `g++ -std=c++17 -O2 src/system_discovery.cpp -o system_discovery`

## Python (`python/`)

Needs `psutil` (on Arch: `sudo pacman -S python-psutil`).

```bash
cd python
pip install -r requirements.txt
python system_discovery.py
```

## Java (`java/`)

Shows system and network info (no USB section). Option 3 exits.

```bash
cd java
javac AdvancedSystemDiscoveryTool.java
java AdvancedSystemDiscoveryTool
```

---
Created by EDX/Matt
