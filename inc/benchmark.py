import csv
import re
import statistics
import subprocess
from pathlib import Path

ROUNDS = [100_000, 1_000_000, 10_000_000, 100_000_000]
THREADS = [1, 2, 4, 8, 16, 32]
REPEATS = 5

ROOT = Path(__file__).resolve().parent
PROGRAM = ROOT / "build/lab3"
OUTPUT = ROOT.parent / "benchmark"

def run(rounds, threads):
    output = subprocess.check_output(
        [str(PROGRAM), "--threads", str(threads), "--rounds", str(rounds)],
        text=True,
    )
    seconds = float(re.search(r"Затраченное время: ([\d.]+)", output).group(1))
    matches = int(re.search(r"Количество совпадений: (\d+)", output).group(1))
    probability = float(re.search(r"Вероятность совпадения: ([\d.]+)", output).group(1))
    return seconds, matches, probability


def main():
    subprocess.run(
        ["make", "-C", str(ROOT)],
        check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    OUTPUT.mkdir(exist_ok=True)
    times = {}

    with (OUTPUT / "results.csv").open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(["rounds", "threads", "repeat", "seconds", "matches", "probability"])

        for rounds in ROUNDS:
            for repeat in range(1, REPEATS + 1):
                for threads in THREADS:
                    seconds, matches, probability = run(rounds, threads)
                    times.setdefault((rounds, threads), []).append(seconds)
                    writer.writerow([rounds, threads, repeat, seconds, matches, probability])

    with (OUTPUT / "summary.csv").open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(["rounds", "threads", "median_seconds", "speedup", "efficiency_percent"])

        for rounds in ROUNDS:
            baseline = statistics.median(times[rounds, 1])
            for threads in THREADS:
                median = statistics.median(times[rounds, threads])
                speedup = baseline / median
                writer.writerow([rounds, threads, median, speedup, 100 * speedup / threads])



if __name__ == "__main__":
    main()
