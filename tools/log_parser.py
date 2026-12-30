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

    