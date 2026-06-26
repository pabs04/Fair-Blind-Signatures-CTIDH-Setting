#!/usr/bin/env python3
"""Summarize the time_ms column of an FBS benchmark CSV export."""

import argparse
import csv
import statistics
import sys
from pathlib import Path


TIME_COLUMN_NAME = "time_ms"


def parse_times(csv_path: Path) -> list[float]:
    times: list[float] = []

    with csv_path.open(newline="", encoding="utf-8") as handle:
        reader = csv.reader(handle)
        header = next(reader, None)
        if header is None:
            raise ValueError("CSV file is empty")
        try:
            time_column_index = header.index(TIME_COLUMN_NAME)
        except ValueError as error:
            raise ValueError(f"CSV header has no {TIME_COLUMN_NAME!r} column") from error

        for line_number, row in enumerate(reader, start=2):
            if not row:
                continue
            if len(row) <= time_column_index:
                raise ValueError(f"line {line_number} has no {TIME_COLUMN_NAME!r} value")
            try:
                times.append(float(row[time_column_index]))
            except ValueError as error:
                raise ValueError(
                    f"line {line_number} {TIME_COLUMN_NAME!r} value is not a time in milliseconds"
                ) from error

    if not times:
        raise ValueError("CSV file contains no benchmark rows")
    return times


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Report mean, median, and standard deviation of FBS CSV time_ms values."
    )
    parser.add_argument("csv_file", type=Path, help="FBS benchmark CSV file")
    args = parser.parse_args()

    try:
        times = parse_times(args.csv_file)
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    deviation = statistics.stdev(times) if len(times) > 1 else 0.0
    print(f"runs: {len(times)}")
    print(f"mean_ms: {statistics.mean(times):.6f}")
    print(f"median_ms: {statistics.median(times):.6f}")
    print(f"stddev_ms: {deviation:.6f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
