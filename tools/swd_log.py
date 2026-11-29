#!/usr/bin/env python3
"""Show the board's DATA lines through ST-Link, without a UART adapter (the chip keeps running).
Reads the UART transmit buffer from RAM. Usage: python3 tools/swd_log.py [seconds]   (default 30)
Needs APP_TEST 0 firmware, flashed from the current build/Debug/lthtn.elf.
"""
import glob
import os
import re
import subprocess
import sys
import time

from uart_logger import COLUMNS, parse_line

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ELF = os.path.join(ROOT, "build/Debug/lthtn.elf")
PROGRAMMER = os.path.expanduser("~/.local/share/stm32cube/bundles/programmer/2.24.0+st.1/bin/STM32_Programmer_CLI")
NM = "/opt/st/stm32cubeide_*/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-nm"


def newest_line(ring):
    """Return the fields of the newest complete DATA line in the ring buffer bytes, or None."""
    text = (ring + ring).decode("ascii", errors="replace")   # doubled: a line may wrap around the end
    rows = [parse_line(m) for m in re.findall(r"DATA,[^\r\n\0]*(?=\r\n)", text)]
    return max((r for r in rows if r), key=lambda r: int(r[0]), default=None)


def find_buffer():
    nm = sorted(glob.glob(NM))
    if not nm:
        sys.exit("arm-none-eabi-nm not found")
    out = subprocess.run([nm[-1], "-S", ELF], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[3] == "txb":            # txb in Src/BSP/bsp_uart.c
            return int(parts[0], 16), int(parts[1], 16)
    sys.exit("symbol txb not found in " + ELF)


def read_ram(addr, size):
    run = subprocess.run([PROGRAMMER, "-c", "port=SWD", "mode=HOTPLUG", "-r8", hex(addr), str(size)],
                         capture_output=True, text=True, errors="replace")
    data = bytearray()
    for line in run.stdout.splitlines():
        m = re.search(r"0x[0-9A-F]{8} : ([0-9A-F ]+)", line)
        if m:
            data += bytes.fromhex(m.group(1))
    if len(data) < size:
        sys.exit("ST-Link read failed:\n" + run.stdout[-500:])
    return bytes(data[:size])


def main(argv):
    addr, size = find_buffer()
    end = time.time() + (float(argv[1]) if len(argv) > 1 else 30)
    last = None
    print(",".join(COLUMNS[1:]), flush=True)
    while time.time() < end:
        row = newest_line(read_ram(addr, size))
        if row and row != last:
            print(",".join(row), "" if row[3] else "  <- no temperature", flush=True)
            last = row
        time.sleep(0.5)
    if last is None:
        sys.exit("no DATA line found: is the APP_TEST 0 firmware running?")


if __name__ == "__main__":
    main(sys.argv)
