import serial
import statistics
import csv
import time
from log_parser import parse_line

with serial.Serial("COM6", 115200, timeout=1) as port:

    stamp = time.strftime("%Y%m%d_%H%M%S")

    with open(f"logs/run_{stamp}.csv", "w", newline="") as f:
        start = time.monotonic()
        writer = csv.writer(f)
        writer.writerow(["time_s", "tilt", "servo"])

        tilts = []
        bad_lines = 0

        for _ in range(100):
            raw = port.readline()
            text = raw.decode("ascii", errors="replace")
            parsed_text = parse_line(text)
            if parsed_text is not None:
                timestamp = time.monotonic() - start
                tilt, servo = parsed_text
                tilts.append(tilt)
                writer.writerow([timestamp, tilt, servo])
                print(f"Tilt: {tilt:.3f}")
            else:
                bad_lines += 1
        print(f"Log file saved to: logs/run_{stamp}.csv")
try:
    mean = statistics.mean(tilts)
    stdev = statistics.stdev(tilts)
    spread = max(tilts) - min(tilts)
    print("Additional Statistics:")
    print(f"Mean: {mean:.3f}")
    print(f"Standard Deviation: {stdev:.3f}")
    print(f"Spread: {spread:.2f}")
    print(f"Good lines: {len(tilts)}, Bad lines: {bad_lines}")
except (statistics.StatisticsError):
    print(f"Fewer than 2 good lines.")
    print(f"Good lines: {len(tilts)}, Bad lines: {bad_lines}")