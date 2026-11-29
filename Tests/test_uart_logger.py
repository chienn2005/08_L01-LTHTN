"""python3 Tests/test_uart_logger.py   (needs gcc; uses a pseudo-terminal as the serial port)"""
import csv, os, pty, signal, subprocess, sys, tempfile, time, tty

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(root, "tools"))
from uart_logger import parse_line

with tempfile.TemporaryDirectory() as tmp:
    exe, out = os.path.join(tmp, "t"), os.path.join(tmp, "log.csv")
    inc = [f"-I{root}/{d}" for d in ("Src/App", "Src/BSP", "Src/MiddleWare/Console", "Src/MiddleWare/Common", "Src/Driver/Components/rtc")]
    src = [f"{root}/{s}" for s in ("Tests/test_log.c", "Src/App/app_log.c", "Src/MiddleWare/Console/console.c")]
    subprocess.run(["gcc", *inc, *src, "-o", exe], check=True)
    data = subprocess.run([exe], check=True, capture_output=True).stdout
    rows = [parse_line(l) for l in data.decode().splitlines()]
    assert rows == [["0", "0", "0", "28.5", "0", "1", "0", "0"],
                    ["4000000000", "100", "1", "-0.5", "0", "1", "0", "95"],
                    ["1000", "45", "0", "-10.5", "0", "1", "0", "60"],
                    ["2000", "45", "0", "", "0", "1", "0", ""]], rows
    for bad in ("", "[INFO] boot", "DATA,1,2", "DATA,x,0,0,1.0,0,0,0,50", "ATA,1,0,0,1.0,0,0,0,50", "DATA,1,0,0,1.0,0,0,0"):
        assert parse_line(bad) is None, bad

    master, slave = pty.openpty()
    tty.setraw(slave)
    for _ in range(2):                                   # second run appends, header only once
        p = subprocess.Popen([sys.executable, f"{root}/tools/uart_logger.py", os.ttyname(slave), out],
                             stdout=subprocess.PIPE)
        assert p.stdout.readline().startswith(b"logging")
        os.write(master, b"noise\r\n" + data[:10])       # a line split across two reads
        time.sleep(0.1)
        os.write(master, data[10:])
        time.sleep(0.3)
        p.send_signal(signal.SIGINT)
        p.communicate(timeout=5)
        assert p.returncode == 0
    saved = list(csv.reader(open(out)))
    assert len(saved) == 9 and saved[0][0] == "time" and [r[1:] for r in saved[1:]] == rows * 2, saved
print("uart logger: OK")
