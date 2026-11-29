"""python3 Tests/test_swd_log.py   (no board needed)"""
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
from swd_log import newest_line

old = b"DATA,1000,45,0,28.5,0,0,0,60\r\n"
new = b"DATA,2002,46,1,,0,0,0,\r\n"
ring = old + new + b"\0" * 20
assert newest_line(ring) == ["2002", "46", "1", "", "0", "0", "0", ""]
cut = len(old) + 9                                       # newest line wraps around the end
assert newest_line(ring[cut:] + ring[:cut])[0] == "2002"
assert newest_line(b"\0" * 64) is None
assert newest_line(b"DATA,5,1,0,") is None               # unfinished line
print("swd log: OK")
