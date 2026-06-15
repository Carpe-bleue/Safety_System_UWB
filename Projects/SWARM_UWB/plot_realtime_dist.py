#!/usr/bin/env python3
import argparse
import re
import sys
from collections import deque

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import serial


LINE_RE = re.compile(r"^>(.+)$")
PAIR_RE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*):([-+]?[0-9]*\.?[0-9]+)")


def parse_line(line: str):
    """Parse lines like: >dist_m:0.871,seq:88"""
    m = LINE_RE.match(line.strip())
    if not m:
        return None

    payload = m.group(1)
    pairs = PAIR_RE.findall(payload)
    if not pairs:
        return None

    data = {}
    for key, value in pairs:
        try:
            data[key] = float(value)
        except ValueError:
            return None
    return data


def main():
    parser = argparse.ArgumentParser(description="Real-time serial plot for UWB distance lines")
    parser.add_argument("--port", required=True, help="Serial port, e.g. /dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("--window", type=int, default=200, help="Visible sample window")
    args = parser.parse_args()

    try:
        ser = serial.Serial(args.port, args.baud, timeout=0.1)
    except Exception as exc:
        print(f"Could not open serial port {args.port}: {exc}", file=sys.stderr)
        sys.exit(1)

    x_vals = deque(maxlen=args.window)
    y_vals = deque(maxlen=args.window)
    seq_vals = deque(maxlen=args.window)
    sample = 0

    fig, ax = plt.subplots(figsize=(9, 4.8))
    (line_dist,) = ax.plot([], [], label="dist_m")
    ax.set_title("UWB Distance (Real Time)")
    ax.set_xlabel("Sample")
    ax.set_ylabel("Distance (m)")
    ax.set_ylim(0, 1.5)
    ax.grid(True, alpha=0.3)
    ax.legend(loc="upper right")

    def update(_):
        nonlocal sample

        for _ in range(30):
            raw = ser.readline()
            if not raw:
                break

            try:
                text = raw.decode("utf-8", errors="ignore").strip()
            except Exception:
                continue

            data = parse_line(text)
            if not data:
                continue

            if "dist_m" not in data:
                continue

            dist = data["dist_m"]
            x_vals.append(sample)
            y_vals.append(dist)

            if "seq" in data:
                seq_vals.append(int(data["seq"]))
            sample += 1

        if not x_vals:
            return (line_dist,)

        line_dist.set_data(list(x_vals), list(y_vals))

        xmin = min(x_vals)
        xmax = max(x_vals)
        if xmin == xmax:
            xmax = xmin + 1
        ax.set_xlim(xmin, xmax)

        if seq_vals:
            ax.set_title(f"UWB Distance (Real Time) - seq {seq_vals[-1]}")

        return (line_dist,)

    ani = FuncAnimation(fig, update, interval=100, blit=False, cache_frame_data=False)

    try:
        plt.tight_layout()
        plt.show()
    finally:
        ani.event_source.stop()
        ser.close()


if __name__ == "__main__":
    main()
