#!/usr/bin/env python3
"""Read DATA lines from the board's UART and append them to a CSV file.
Usage: python3 tools/uart_logger.py [port] [file.csv]     (default /dev/ttyUSB0 garden_log.csv)
"""
# shortcut: termios = Linux/macOS only, no install needed; switch to pyserial if Windows is required
import csv
import datetime
import os
import sys
import termios
import tty

# same order as app_log_data() in Src/App/app_log.c
COLUMNS = ["time", "board_ms", "soil_pct", "dark", "temp_c", "pump", "fan", "light", "air_hum_pct"]


def parse_line(line):
    """Return the 8 board fields of a valid DATA line, else None. temp_c and air_hum_pct may be empty."""
    parts = line.strip().split(",")
    if len(parts) != len(COLUMNS) or parts[0] != "DATA":
        return None
    fields = parts[1:]
    try:
        for name, value in zip(COLUMNS[1:], fields):
            if name == "temp_c":
                float(value or 0)
            elif name == "air_hum_pct":
                int(value or 0)
            else:
                int(value)
    except ValueError:
        return None
    return fields


def open_port(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOCTTY)
    tty.setraw(fd)                       # 8 data bits, no parity, no line editing
    attr = termios.tcgetattr(fd)
    attr[2] = (attr[2] | termios.CLOCAL | termios.CREAD) & ~(termios.CSTOPB | getattr(termios, "CRTSCTS", 0))
    attr[4] = attr[5] = termios.B115200
    attr[6][termios.VMIN], attr[6][termios.VTIME] = 1, 0
    termios.tcsetattr(fd, termios.TCSANOW, attr)
    return fd


def read_lines(fd):
    buf = b""
    while True:
        chunk = os.read(fd, 256)
        if not chunk:
            return
        *lines, buf = (buf + chunk).split(b"\n")
        for line in lines:
            yield line.decode("ascii", errors="replace")


def main(argv):
    port = argv[1] if len(argv) > 1 else "/dev/ttyUSB0"
    out = argv[2] if len(argv) > 2 else "garden_log.csv"
    try:
        fd = open_port(port)
    except (OSError, termios.error) as e:
        sys.exit(f"cannot open {port}: {e}")
    with open(out, "a", newline="") as f:
        writer = csv.writer(f)
        if f.tell() == 0:
            writer.writerow(COLUMNS)
            f.flush()
        print(f"logging {port} -> {out} (Ctrl+C to stop)", flush=True)
        try:
            for line in read_lines(fd):
                fields = parse_line(line)
                if fields is None:
                    print("skip:", line.strip(), flush=True)
                    continue
                row = [datetime.datetime.now().isoformat(sep=" ", timespec="seconds"), *fields]
                writer.writerow(row)
                f.flush()                # keep the data even if the cable or the script is cut
                print(*row, sep=",", flush=True)
            sys.exit(f"{port} closed")
        except KeyboardInterrupt:
            print("\nstopped")
        except OSError as e:
            sys.exit(f"lost {port}: {e}")
        finally:
            os.close(fd)


if __name__ == "__main__":
    main(sys.argv)
