import csv
import sys
import matplotlib.pyplot as plt

if len(sys.argv) < 2:
    print("Usage: log_plot.py <csv file>")
    sys.exit(1)

path = sys.argv[1]

with open(path, newline="") as f:
    reader = csv.DictReader(f)
    times = []
    tilts = []
    servos = []
    for row in reader:
        times.append(float(row["time_s"]))
        tilts.append(float(row["tilt"]))
        servos.append(float(row["servo"]))

plt.plot(times, tilts, label="Tilt")
plt.plot(times, servos, label="Servo")
plt.title(path)
plt.xlabel("Time (s)")
plt.ylabel("Tilt, Servo (°)")
plt.legend()
plt.grid(True)
if path.endswith(".csv"):
    plt.savefig(path.replace(".csv", ".png"))
else:
    print("Usage: log_plot.py <csv file>")
    sys.exit(1)
plt.show()