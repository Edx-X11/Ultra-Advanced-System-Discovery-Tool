// E_DX's Ultra Advanced System Discovery Tool (Rust version)
// Uses only the standard library: reads Linux's /proc and /sys, so there is
// nothing to download and nothing that breaks when a crate changes.

use std::fs;
use std::io::{self, Write};
use std::path::Path;
use std::process::Command;

const BOLD: &str = "\x1b[1m";
const BLUE: &str = "\x1b[1;34m";
const YELLOW: &str = "\x1b[33m";
const GREEN: &str = "\x1b[32m";
const MAGENTA: &str = "\x1b[35m";
const RESET: &str = "\x1b[0m";

fn main() {
    loop {
        println!("{BLUE}E_DX's Ultra Advanced System Discovery Tool{RESET}");
        println!("Choose an option:");
        println!("1. Display System Information");
        println!("2. Display Network Information");
        println!("3. Display USB Devices");
        println!("4. Exit");

        match get_user_input() {
            Some(1) => display_system_info(),
            Some(2) => display_network_info(),
            Some(3) => display_usb_devices(),
            Some(4) | None => exit_script(), // None = end of input (Ctrl+D)
            _ => println!("Invalid choice. Please select a valid option."),
        }
        println!();
    }
}

/// Reads a menu choice. Returns None at end of input.
fn get_user_input() -> Option<usize> {
    print!("> ");
    io::stdout().flush().ok();
    let mut input = String::new();
    match io::stdin().read_line(&mut input) {
        Ok(0) | Err(_) => None,
        Ok(_) => Some(input.trim().parse().unwrap_or(0)),
    }
}

/// A file's contents, trimmed, or None if it can't be read.
fn read(path: impl AsRef<Path>) -> Option<String> {
    fs::read_to_string(path).ok().map(|s| s.trim().to_string()).filter(|s| !s.is_empty())
}

fn display_system_info() {
    println!("{BOLD}System Information:{RESET}");

    let os = fs::read_to_string("/etc/os-release").ok().and_then(|t| {
        t.lines()
            .find_map(|l| l.strip_prefix("PRETTY_NAME="))
            .map(|v| v.trim_matches('"').to_string())
    });
    println!("Operating System: {}", os.unwrap_or_else(|| std::env::consts::OS.to_string()));
    println!("Host Name: {}", read("/proc/sys/kernel/hostname").unwrap_or_else(|| "N/A".into()));
    println!("Kernel Version: {}", read("/proc/sys/kernel/osrelease").unwrap_or_else(|| "N/A".into()));

    let cpuinfo = fs::read_to_string("/proc/cpuinfo").unwrap_or_default();
    let field = |name: &str| {
        cpuinfo
            .lines()
            .find(|l| l.starts_with(name))
            .and_then(|l| l.split_once(':'))
            .map(|(_, v)| v.trim().to_string())
    };
    println!("CPU: {}", field("model name").unwrap_or_else(|| "N/A".into()));
    let threads = cpuinfo.lines().filter(|l| l.starts_with("processor")).count();
    if let Some(cores) = field("cpu cores") {
        println!("Number of CPU Cores: {cores}");
    }
    println!("Number of Processors: {threads}");

    let meminfo = fs::read_to_string("/proc/meminfo").unwrap_or_default();
    let mem_kb = |key: &str| {
        meminfo
            .lines()
            .find(|l| l.starts_with(key))
            .and_then(|l| l.split_whitespace().nth(1))
            .and_then(|v| v.parse::<u64>().ok())
    };
    if let (Some(total), Some(avail)) = (mem_kb("MemTotal:"), mem_kb("MemAvailable:")) {
        println!("Memory: {} MB used / {} MB total", (total - avail) / 1024, total / 1024);
    }

    if let Some(secs) = read("/proc/uptime")
        .and_then(|u| u.split_whitespace().next().map(str::to_string))
        .and_then(|s| s.parse::<f64>().ok())
    {
        let s = secs as u64;
        println!("Uptime: {}d {}h {}m", s / 86400, (s % 86400) / 3600, (s % 3600) / 60);
    }
}

fn display_network_info() {
    println!("{BOLD}Network Information:{RESET}");
    let Ok(entries) = fs::read_dir("/sys/class/net") else {
        println!("Network information isn't available on this system.");
        return;
    };
    let mut names: Vec<String> = entries.flatten().map(|e| e.file_name().to_string_lossy().into_owned()).collect();
    names.sort();

    for name in names {
        let base = Path::new("/sys/class/net").join(&name);
        println!("Interface: {YELLOW}{name}{RESET}");
        let bytes = |f: &str| read(base.join("statistics").join(f)).unwrap_or_else(|| "0".into());
        println!("  Received: {} B", bytes("rx_bytes"));
        println!("  Sent: {} B", bytes("tx_bytes"));

        // IPv4 addresses from the `ip` tool, if it's installed
        if let Ok(out) = Command::new("ip").args(["-o", "-4", "addr", "show", "dev", &name]).output() {
            for line in String::from_utf8_lossy(&out.stdout).lines() {
                if let Some(addr) = line.split_whitespace().skip_while(|w| *w != "inet").nth(1) {
                    println!("  {GREEN}IPv4 Address: {addr}{RESET}");
                }
            }
        }
        if let Some(mac) = read(base.join("address")).filter(|m| m != "00:00:00:00:00:00") {
            println!("  {GREEN}MAC Address: {mac}{RESET}");
        }
    }
}

fn display_usb_devices() {
    println!("{BOLD}Connected USB Devices:{RESET}");
    let Ok(entries) = fs::read_dir("/sys/bus/usb/devices") else {
        println!("USB information isn't available on this system.");
        return;
    };
    let mut found = 0;
    let mut devices: Vec<_> = entries.flatten().map(|e| e.path()).collect();
    devices.sort();
    for dev in devices {
        // real devices have an idVendor file; interfaces (e.g. 1-1:1.0) don't
        let (Some(vendor), Some(product_id)) = (read(dev.join("idVendor")), read(dev.join("idProduct"))) else {
            continue;
        };
        let name = read(dev.join("product")).unwrap_or_else(|| "Unknown device".into());
        let maker = read(dev.join("manufacturer")).map(|m| format!(" ({m})")).unwrap_or_default();
        println!("Device: {YELLOW}{name}{maker}{RESET}");
        println!("  Vendor ID: {MAGENTA}{vendor}{RESET}");
        println!("  Product ID: {MAGENTA}{product_id}{RESET}");
        found += 1;
    }
    if found == 0 {
        println!("No USB devices found.");
    }
}

fn exit_script() -> ! {
    println!("\nThank you for using E_DX's Ultra Advanced System Discovery Tool!");
    std::process::exit(0);
}
