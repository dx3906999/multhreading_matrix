import subprocess
import os
import csv
import re

if __name__ == "__main__":
    match_format = re.compile(r"Run time taken: (\d+\.?\d*) seconds\n")
    os.makedirs("data", exist_ok=True)
    os.makedirs("data/windows", exist_ok=True)
    os.makedirs("data/linux", exist_ok=True)
    thread_counts = [1,10,100] if os.name == "nt" else [1,2,3,4,5,6,7,8,9,10,100]
    matrix_sizes = [100, 300, 500, 700, 1000]

    platform = "windows" if os.name == "nt" else "linux"

    for threads in thread_counts:
        filename = f"data/{platform}/matrix_mul_{threads}_threads.csv"
        with open(filename, mode='w', newline='') as file:
            writer = csv.writer(file)
            writer.writerow(["Matrix Size", "Time Taken"])
            for size in matrix_sizes:
                result = subprocess.run([f"./bin/{platform}/lab3"] + [str(size)]*4 + [str(threads)], capture_output=True, text=True)
                match = match_format.search(result.stdout)
                time = float(match.group(1)) if match else 0.0
                writer.writerow([size, time])