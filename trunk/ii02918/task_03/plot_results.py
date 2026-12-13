import sys
import csv
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

def read_csv(path):
    taus, setpoints, outputs, errors, controls = [], [], [], [], []
    with open(path, 'r', encoding='utf-8') as f:
        reader = csv.DictReader(f)
        for row in reader:
            taus.append(int(row['tau']))
            setpoints.append(float(row['setpoint']))
            outputs.append(float(row['output']))
            errors.append(float(row['error']))
            controls.append(float(row['control']))
    return taus, setpoints, outputs, errors, controls

def main():
    if len(sys.argv) < 3:
        print("Usage: python plot_results.py <csv_file> <output_png>")
        sys.exit(1)

    csv_file = sys.argv[1]
    out_png  = sys.argv[2]

    taus, setpoints, outputs, _, controls = read_csv(csv_file)

    _, ax1 = plt.subplots(figsize=(10, 6))

    # График переходного процесса
    ax1.plot(taus, setpoints, 'r--', label='Setpoint (w)')
    ax1.plot(taus, outputs, 'b-', label='Output (y)')
    ax1.set_xlabel('Step (tau)')
    ax1.set_ylabel('Temperature (y)')
    ax1.grid(True)
    ax1.legend(loc='upper left')

    # Второй график для управления
    ax2 = ax1.twinx()
    ax2.plot(taus, controls, 'g-.', alpha=0.6, label='Control (u)')
    ax2.set_ylabel('Control (u)')
    ax2.legend(loc='upper right')

    plt.title('PID Control Transient Process')
    plt.tight_layout()
    plt.savefig(out_png, dpi=150)
    print(f"[OK] Saved plot: {out_png}")

if __name__ == "__main__":
    main()