#!/usr/bin/env python3
"""Reproduce the report's synthetic regime-change backtest."""
import argparse
import csv
import io
from pathlib import Path
import random
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    app = parser.parse_args().app.resolve()
    # Four hundred observations per regime; the same held-out periods are
    # used for both windows so the comparison does not mix warm-up lengths.
    change = 400
    count = 800
    rng = random.Random(2026)
    losses = [(int(rng.random() * 2001) - 1000) * (1 if i < change else 3)
              for i in range(count)]
    periods = {"calm": (250, 400), "transition": (400, 450), "later": (450, 800)}
    print("window,period,forecasts,exceptions,exception_rate_pct,mean_var,mean_es")
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "losses.csv"
        with path.open("w", encoding="utf-8", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(["loss"])
            writer.writerows((loss,) for loss in losses)
        for window in (50, 250):
            completed = subprocess.run(
                [str(app), "--input", str(path), "--window", str(window),
                 "--confidence-bps", "9500"],
                check=True, capture_output=True, text=True, timeout=30,
            )
            rows = list(csv.DictReader(io.StringIO(completed.stdout)))
            for name, (start, end) in periods.items():
                period = rows[start - window:end - window]
                if [int(row["observation"]) for row in period] != list(range(start + 1, end + 1)):
                    raise ValueError("forecasts do not match the expected held-out period")
                size = len(period)
                exceptions = sum(int(row["var_exception"]) for row in period)
                var = sum(float(row["value_at_risk"]) for row in period) / size
                es = sum(float(row["expected_shortfall"]) for row in period) / size
                print(f"{window},{name},{size},{exceptions},{100 * exceptions / size:.2f},"
                      f"{var:.2f},{es:.2f}")


if __name__ == "__main__":
    main()
