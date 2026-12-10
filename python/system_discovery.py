"""E_DX's Ultra Advanced System Discovery Tool (Python version). Linux only.

Needs psutil (pip install -r requirements.txt). USB devices are read
from /sys, so no extra USB library is required.
"""
import os
import platform
import socket
import sys

try:
    import psutil
except ImportError:
    sys.exit("psutil is missing: run  pip install -r requirements.txt  (or  sudo pacman -S python-psutil  on Arch)")

BOLD, BLUE, YELLOW, GREEN, MAGENTA, RESET = "\x1b[1m", "\x1b[1;34m", "\x1b[33m", "\x1b[32m", "\x1b[35m", "\x1b[0m"


def read(path):
    try:
        with open(path) as f:
            return f.readline().strip()
    except OSError:
        return ""


def os_name():
    try:
        with open("/etc/os-release") as f:
            for line in f:
                if line.startswith("PRETTY_NAME="):
                    return line.split("=", 1)[1].strip().strip('"')
    except OSError:
        pass
    return platform.system()


def cpu_name():
    try:
        with open("/proc/cpuinfo") as f:
            for line in f:
                if line.startswith("model name"):
                    return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.processor() or platform.machine()


def get_user_input():
    print("Choose an option:\n1. Display System Information\n2. Display Network Information\n"
          "3. Display USB Devices\n4. Exit")
    try:
        return input("> ").strip()
    except EOFError:
        return "4"


def display_system_info():
    print(f"{BOLD}System Information:{RESET}")
    print("Operating System:", os_name())
    print("Host Name:", platform.node())
    print("Kernel Version:", platform.release())
    print("CPU:", cpu_name())
    print("Number of CPU Cores:", psutil.cpu_count(logical=False))
    print("Number of Processors:", psutil.cpu_count(logical=True))
    mem = psutil.virtual_memory()
    print(f"Memory: {(mem.total - mem.available) // 2**20} MB used / {mem.total // 2**20} MB total")


def display_network_info():
    print(f"{BOLD}Network Information:{RESET}")
    io = psutil.net_io_counters(pernic=True)
    for name, addrs in sorted(psutil.net_if_addrs().items()):
        print("Interface:", YELLOW + name + RESET)
        if name in io:
            print(f"  Received: {io[name].bytes_recv} B\n  Sent: {io[name].bytes_sent} B")
        for a in addrs:   # each address type is printed on its own, so a missing IPv4 doesn't hide the MAC
            if a.family == socket.AF_INET:
                print("  IPv4 Address:", GREEN + a.address + RESET)
            elif a.family == psutil.AF_LINK and a.address and a.address != "00:00:00:00:00:00":
                print("  MAC Address:", GREEN + a.address + RESET)


def display_usb_devices():
    print(f"{BOLD}Connected USB Devices:{RESET}")
    base = "/sys/bus/usb/devices"
    found = 0
    for dev in sorted(os.listdir(base)) if os.path.isdir(base) else []:
        path = os.path.join(base, dev)
        vendor, product = read(f"{path}/idVendor"), read(f"{path}/idProduct")
        if not vendor or not product:
            continue   # USB interfaces, not devices
        name = read(f"{path}/product") or "Unknown device"
        maker = read(f"{path}/manufacturer")
        print("Device:", YELLOW + name + (f" ({maker})" if maker else "") + RESET)
        print("  Vendor ID:", MAGENTA + vendor + RESET)
        print("  Product ID:", MAGENTA + product + RESET)
        found += 1
    if not found:
        print("No USB devices found.")


def main():
    actions = {"1": display_system_info, "2": display_network_info, "3": display_usb_devices}
    while True:
        print(f"{BLUE}E_DX's Ultra Advanced System Discovery Tool{RESET}")
        choice = get_user_input()
        if choice == "4":
            print("\nThank you for using E_DX's Ultra Advanced System Discovery Tool!")
            return
        actions.get(choice, lambda: print("Invalid choice. Please select a valid option."))()
        print()


if __name__ == "__main__":
    main()
