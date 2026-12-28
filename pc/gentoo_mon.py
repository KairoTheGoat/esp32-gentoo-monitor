#!/usr/bin/env python3
import os, sys, time, glob, termios, tty

def pick_port():
    if len(sys.argv) > 1:
        return sys.argv[1]
    for p in ("/dev/ttyACM1", "/dev/ttyACM0"):
        if os.path.exists(p):
            return p
    sys.exit("No /dev/ttyACM* found. Is the ESP32 plugged in?")

def read_cpu():
    with open("/proc/stat") as f:
        parts = f.readline().split()[1:]
    vals = list(map(int, parts[:8]))
    idle = vals[3] + vals[4]
    total = sum(vals)
    return idle, total

def read_ram_pct():
    info = {}
    with open("/proc/meminfo") as f:
        for line in f:
            k, v = line.split(":", 1)
            info[k] = int(v.strip().split()[0])
    total = info["MemTotal"]
    avail = info.get("MemAvailable", info.get("MemFree", 0))
    return int(round((total - avail) * 100.0 / total))

def read_temp():
    # Try hwmon first
    for path in glob.glob("/sys/class/hwmon/hwmon*/temp*_input"):
        try:
            val = int(open(path).read().strip())
            if val > 0:
                return val // 1000
        except Exception:
            pass
    # Fallback thermal zones
    for path in glob.glob("/sys/class/thermal/thermal_zone*/temp"):
        try:
            val = int(open(path).read().strip())
            if val > 0:
                return val // 1000
        except Exception:
            pass
    return 0

def read_uptime_str():
    sec = int(float(open("/proc/uptime").read().split()[0]))
    d, sec = divmod(sec, 86400)
    h, sec = divmod(sec, 3600)
    m = sec // 60
    if d > 0:
        return f"{d}d{h}h"
    return f"{h}h{m:02d}m"

def main():
    port = pick_port()
    print(f"Sending stats to {port} (Ctrl+C to stop)")
    fd = os.open(port, os.O_WRONLY | os.O_NOCTTY)
    tty.setraw(fd)
    attrs = termios.tcgetattr(fd)
    attrs[4] = attrs[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, attrs)

    prev_idle, prev_total = read_cpu()
    try:
        while True:
            time.sleep(1.0)
            idle, total = read_cpu()
            d_idle = idle - prev_idle
            d_total = total - prev_total
            prev_idle, prev_total = idle, total
            cpu = 100 if d_total == 0 else int(round(100.0 * (d_total - d_idle) / d_total))

            ram = read_ram_pct()
            temp = read_temp()
            load = float(open("/proc/loadavg").read().split()[0])
            up = read_uptime_str()

            line = f"{cpu},{ram},{temp},{load:.2f},{up}\n".encode()
            os.write(fd, line)
    except KeyboardInterrupt:
        pass
    finally:
        os.close(fd)

if __name__ == "__main__":
    main()
