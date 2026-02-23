#!/usr/bin/env python3
"""Simple serial monitor. Usage: python serial_monitor.py COM11 115200"""
import sys
import serial
import time

def main():
    if len(sys.argv) < 3:
        print("Usage: python serial_monitor.py <PORT> <BAUD>")
        sys.exit(1)

    port = sys.argv[1]
    baud = int(sys.argv[2])

    print(f"Opening {port} at {baud} baud. Ctrl+C to exit.")
    try:
        with serial.Serial(port, baud, timeout=1) as ser:
            time.sleep(0.1)
            ser.reset_input_buffer()
            while True:
                line = ser.readline()
                if line:
                    print(line.decode("utf-8", errors="replace"), end="", flush=True)
    except KeyboardInterrupt:
        print("\n[monitor stopped]")
    except serial.SerialException as e:
        print(f"Serial error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()
