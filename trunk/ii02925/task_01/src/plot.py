import csv
import os
import matplotlib.pyplot as plt


def main():
    csv_path = "results.csv"
    if not os.path.exists(csv_path):
        print(f"Error: {csv_path} not found.")
        return

    steps = []
    u_vals = []
    y_vals = []
    model_name = "Model"
    signal_name = "Signal"

    with open(csv_path, mode="r", encoding="utf-8") as file:
        reader = csv.DictReader(file)
        for row in reader:
            steps.append(int(row["step"]))
            u_vals.append(float(row["u"]))
            y_vals.append(float(row["y"]))
            model_name = row["model"]
            signal_name = row["signal"]

    if not steps:
        print("CSV file is empty.")
        return

    plt.figure(figsize=(9, 5))
    plt.plot(steps, u_vals, label="Input u(t)", linestyle="--", color="gray")
    plt.plot(steps, y_vals, label="Output y(t+1)", marker="o", markersize=4, color="tab:blue")

    plt.title(f"{model_name} — {signal_name} Input")
    plt.xlabel("Step (t)")
    plt.ylabel("Value")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()

    plt.savefig("plot.png", dpi=150)
    print("Chart saved to plot.png")
    plt.show()


if __name__ == "__main__":
    main()