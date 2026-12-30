import serial

def parse_line(line):
    try:
        stripped_text = line.strip()
        data_split = stripped_text.split(", ")
        tilt_data = data_split[0].split(" = ")
        servo_data = data_split[1].split(" = ")
        if tilt_data[0] == 'Tilt' and servo_data[0] == 'Servo':
            tilt = float(tilt_data[1])
            servo = float(servo_data[1])
            return tilt, servo
        return None
    except (ValueError, IndexError):
        return None

with serial.Serial("COM6", 115200, timeout=1) as port:
    tilt_lines = []
    bad_lines = 0
    for _ in range(50):
        raw = port.readline()
        text = raw.decode("ascii", errors="replace")
        parsed_text = parse_line(text)
        if parsed_text is not None:
            tilt, servo = parsed_text
            tilt_lines.append(tilt)
            print(f"Tilt: {tilt:.2f}")
        else:
            bad_lines += 1

if len(tilt_lines) == 0:
    print(f"No good lines received. Bad lines: {bad_lines}")
else:
    mean_tilt = sum(tilt_lines) / len(tilt_lines)
    tilt_spread = max(tilt_lines) - min(tilt_lines)
    print(f"Good Lines: {len(tilt_lines)}, Bad Lines: {bad_lines}")
    print(f"Mean: {mean_tilt:.2f}, Spread: {tilt_spread:.2f}")
    tilts_first_half = tilt_lines[:25]
    tilts_second_half = tilt_lines[25:]
    spread_first_half = max(tilts_first_half) - min(tilts_first_half)
    spread_second_half = max(tilts_second_half) - min(tilts_second_half)
    print(f"Half Spread Summary: 1st half = {spread_first_half:.2f}, 2nd half = {spread_second_half:.2f}")
