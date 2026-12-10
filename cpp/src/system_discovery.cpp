// E_DX's Ultra Advanced System Discovery Tool (C++ version)
// Standard C++17 plus Linux's own APIs (/proc, /sys, getifaddrs): no extra libraries.

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;

const char *BOLD = "\x1b[1m", *BLUE = "\x1b[1;34m", *YELLOW = "\x1b[33m",
           *GREEN = "\x1b[32m", *MAGENTA = "\x1b[35m", *RESET = "\x1b[0m";

// First line of a file, or "" if it can't be read
static std::string read_line(const fs::path &p) {
    std::ifstream f(p);
    std::string s;
    std::getline(f, s);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\r')) s.pop_back();
    return s;
}

// Value after "key:" in a file like /proc/cpuinfo
static std::string field(const std::string &file, const std::string &key) {
    std::ifstream f(file);
    for (std::string line; std::getline(f, line);) {
        if (line.rfind(key, 0) == 0) {
            auto c = line.find(':');
            if (c == std::string::npos) continue;
            auto v = line.substr(c + 1);
            v.erase(0, v.find_first_not_of(" \t"));
            return v;
        }
    }
    return "";
}

static int get_user_input() {
    std::cout << "Choose an option:\n"
                 "1. Display System Information\n"
                 "2. Display Network Information\n"
                 "3. Display USB Devices\n"
                 "4. Exit\n> " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) return 4;   // end of input: exit
    try { return std::stoi(line); } catch (...) { return 0; }
}

static void display_system_info() {
    std::cout << BOLD << "System Information:" << RESET << "\n";

    std::string os = "Linux";
    std::ifstream rel("/etc/os-release");
    for (std::string line; std::getline(rel, line);) {
        if (line.rfind("PRETTY_NAME=", 0) == 0) {
            os = line.substr(12);
            os.erase(std::remove(os.begin(), os.end(), '"'), os.end());
        }
    }
    utsname u{};
    uname(&u);
    std::cout << "Operating System: " << os << "\n"
              << "Host Name: " << u.nodename << "\n"
              << "Kernel Version: " << u.release << "\n";

    std::string cpu = field("/proc/cpuinfo", "model name");
    std::cout << "CPU: " << (cpu.empty() ? "N/A" : cpu) << "\n";
    std::string cores = field("/proc/cpuinfo", "cpu cores");
    if (!cores.empty()) std::cout << "Number of CPU Cores: " << cores << "\n";
    std::cout << "Number of Processors: " << get_nprocs() << "\n";

    struct sysinfo si{};
    if (sysinfo(&si) == 0) {
        unsigned long long unit = si.mem_unit ? si.mem_unit : 1;
        unsigned long long total = si.totalram * unit / (1024 * 1024);
        unsigned long long avail = 0;
        try { avail = std::stoull(field("/proc/meminfo", "MemAvailable")) / 1024; } catch (...) {}
        if (avail == 0) avail = (si.freeram + si.bufferram) * unit / (1024 * 1024);
        std::cout << "Memory: " << (total - avail) << " MB used / " << total << " MB total\n";
        long s = si.uptime;
        std::cout << "Uptime: " << s / 86400 << "d " << (s % 86400) / 3600 << "h " << (s % 3600) / 60 << "m\n";
    }
}

static void display_network_info() {
    std::cout << BOLD << "Network Information:" << RESET << "\n";

    // IPv4 addresses per interface, from the kernel
    std::map<std::string, std::vector<std::string>> ips;
    ifaddrs *list = nullptr;
    if (getifaddrs(&list) == 0) {
        for (ifaddrs *a = list; a; a = a->ifa_next) {
            if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET) continue;
            char buf[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in *>(a->ifa_addr)->sin_addr, buf, sizeof buf);
            ips[a->ifa_name].push_back(buf);
        }
        freeifaddrs(list);
    }

    std::set<std::string> names;
    for (const auto &e : fs::directory_iterator("/sys/class/net", fs::directory_options::skip_permission_denied))
        names.insert(e.path().filename().string());

    for (const auto &name : names) {
        fs::path base = fs::path("/sys/class/net") / name;
        auto stat = [&](const char *f) { auto v = read_line(base / "statistics" / f); return v.empty() ? "0" : v; };
        std::cout << "Interface: " << YELLOW << name << RESET << "\n"
                  << "  Received: " << stat("rx_bytes") << " B\n"
                  << "  Sent: " << stat("tx_bytes") << " B\n";
        for (const auto &ip : ips[name]) std::cout << "  " << GREEN << "IPv4 Address: " << ip << RESET << "\n";
        std::string mac = read_line(base / "address");
        if (!mac.empty() && mac != "00:00:00:00:00:00")
            std::cout << "  " << GREEN << "MAC Address: " << mac << RESET << "\n";
    }
}

static void display_usb_devices() {
    std::cout << BOLD << "Connected USB Devices:" << RESET << "\n";
    std::vector<fs::path> devices;
    std::error_code ec;
    for (const auto &e : fs::directory_iterator("/sys/bus/usb/devices", ec)) devices.push_back(e.path());
    std::sort(devices.begin(), devices.end());

    int found = 0;
    for (const auto &dev : devices) {
        std::string vendor = read_line(dev / "idVendor"), product_id = read_line(dev / "idProduct");
        if (vendor.empty() || product_id.empty()) continue;   // interfaces, not devices
        std::string name = read_line(dev / "product"), maker = read_line(dev / "manufacturer");
        std::cout << "Device: " << YELLOW << (name.empty() ? "Unknown device" : name)
                  << (maker.empty() ? "" : " (" + maker + ")") << RESET << "\n"
                  << "  Vendor ID: " << MAGENTA << vendor << RESET << "\n"
                  << "  Product ID: " << MAGENTA << product_id << RESET << "\n";
        ++found;
    }
    if (!found) std::cout << "No USB devices found.\n";
}

int main() {
    while (true) {
        std::cout << BLUE << "E_DX's Ultra Advanced System Discovery Tool" << RESET << "\n";
        switch (get_user_input()) {
            case 1: display_system_info(); break;
            case 2: display_network_info(); break;
            case 3: display_usb_devices(); break;
            case 4:
                std::cout << "\nThank you for using E_DX's Ultra Advanced System Discovery Tool!\n";
                return 0;
            default: std::cout << "Invalid choice. Please select a valid option.\n";
        }
        std::cout << "\n";
    }
}
