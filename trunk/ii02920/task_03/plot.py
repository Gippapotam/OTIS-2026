#!/usr/bin/env python3
"""Графики по CSV. Требуется только стандартная библиотека Python 3."""
import csv
import math
import subprocess
import sys
import tempfile
from html import escape
from pathlib import Path

BLUE, RED, GREEN, INK = "#165ec1", "#b44621", "#087966", "#152e48"


def read_csv(filename):
    with open(filename, encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    return {key: [float(row[key]) if row[key] else None for row in rows]
            for key in ("k", "w", "y", "e", "u")}


def number(x):
    return f"{x:.5g}".replace(".", ",")


def scale(values):
    """Границы оси с удобным шагом между делениями."""
    low, high = min(values), max(values)
    if low == high:
        delta = max(abs(low) * 0.1, 1)
        low, high = low - delta, high + delta
    raw = high / 4 - low / 4
    base = 10 ** math.floor(math.log10(raw)) if raw > 1e-300 else 1e-300
    step = next(v * base for v in (1, 2, 2.5, 5, 10) if v * base >= raw)
    return math.floor(low / step), math.ceil(high / step), step


def chart(filename, title, data, comparison=None):
    """Сверху показана температура, снизу — управление или ошибка настройки."""
    n = len(data["k"]) - 1
    w = data["w"][0]
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="650" viewBox="0 0 1000 650">',
           '<rect width="1000" height="650" fill="white"/>',
           '<g font-family="Arial,DejaVu Sans,sans-serif">']

    def text(x, y, value, size=16, color=INK, anchor="start", bold=False):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
                   f'text-anchor="{anchor}" font-weight="{700 if bold else 400}">{escape(value)}</text>')

    def line(x1, y1, x2, y2, color, width=1, style=""):
        svg.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" '
                   f'stroke="{color}" stroke-width="{width}" {style}/>')

    def panel(top, height, caption, series, control=False):
        left, right = 112, 956
        bottom = top + height
        text(40, top - 19, caption, 18, bold=True)
        values = [v for _, ys, _ in series for v in ys if v is not None]
        if not values:
            text(left, top + 60, "Начальное значение уже в допуске. Воздействие не подавалось.")
            return
        low, high, step = scale(values)

        def x(k):
            return round(left + k * (right - left) / max(n, 1), 2)

        def y(v):
            return round(bottom - (v / step - low) * height / (high - low), 2)

        for i in range(low, high + 1):
            pos = bottom - (i - low) * height / (high - low)
            line(left, pos, right, pos, "#dce4ec" if i else "#adbccc")
            text(left - 12, pos + 5, number(i * step), 15, "#506477", "end")
        for k in sorted({round(n * i / 6) for i in range(7)}):
            line(x(k), top, x(k), bottom, "#e2eaf1")
            text(x(k), bottom + 22, str(k), 15, "#506477", "middle")
        for idx, (name, ys, color) in enumerate(series):
            dash = 'stroke-dasharray="8 5"' if name == "Задание" else ""
            pos = 958 - 147 * (len(series) - idx)
            line(pos, top - 25, pos + 27, top - 25, color, 3, dash)
            text(pos + 36, top - 19, name, 16, color)
            points = []
            for k, val in enumerate(ys):
                if val is None:
                    continue
                points.append(f"{x(k)},{y(val)}")
                if control:
                    points.append(f"{x(k+1)},{y(val)}")
                if (n <= 35 or k == n) and not dash and not control:
                    svg.append(f'<circle cx="{x(k)}" cy="{y(val)}" r="3.4" fill="{color}"/>')
            svg.append(f'<polyline points="{" ".join(points)}" fill="none" stroke="{color}" '
                       f'stroke-width="2.8" stroke-linejoin="round" {dash}/>')

    text(40, 42, title, 26, bold=True)
    text(955, 42, f"Задание {number(w)} °C", 19, GREEN, "end", True)
    line(40, 63, 960, 63, "#ccd8e2")
    if comparison:
        series = [("П", comparison[0], "#745683"), ("ПИ", comparison[1], RED),
                  ("ПИД", data["y"], BLUE)]
        panel(120, 202, "Температура, °C", series + [("Задание", data["w"], GREEN)])
        panel(414, 166, "Ошибка e = w − y, °C",
              [(name, [w - v if k >= 3 else None for k, v in enumerate(ys)], c)
               for name, ys, c in series[1:]] + [("Задание", [0] * (n + 1), GREEN)])
    else:
        panel(120, 202, "Температура, °C", [("Выход y", data["y"], BLUE),
                                            ("Задание", data["w"], GREEN)])
        panel(414, 166, "Управляющий сигнал", [("Сигнал u", data["u"], RED)], True)
    text(535, 635, "Номер шага k", 17, INK, "middle")
    svg.append("</g></svg>")
    Path(filename).write_text("\n".join(svg), encoding="utf-8")


def report():
    """Запускает программу в отдельной папке, сохраняя пользовательский CSV."""
    exe = Path("build/src/ii02920_task03").resolve()
    folder = Path("doc/Screenshots")
    folder.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        def run(inputs):
            subprocess.run([str(exe)], input=inputs, cwd=tmp, check=True,
                           text=True, stdout=subprocess.DEVNULL)
            return read_csv(Path(tmp) / "result.csv")

        for i, (model, goal, steps, label) in enumerate(
                [(1, 10, 30, "1.10"), (1, 30, 30, "1.10"),
                 (2, 0.5, 30, "2.5"), (3, 10, 80, "3.10")], 1):
            data = run(f"{model}\n{goal}\n1\n{steps}\n1\n")
            chart(folder / f"graph{i}.svg", f"Модель {label}  ·  ПИД-регулирование", data)
            print(f"Модель {label}   w = {goal}   y({steps}) = {data['y'][-1]:.8f}")
        params = "1\n10\n1\n15\n2\n0.5\n0.4\n0.1\n0\n1\n0.6\n"
        p, pi, pid = [run(params + f"{ki}\n{kd}\n-100\n100\n")
                      for ki, kd in [(0, 0), (0.5, 0), (0.5, 0.1)]]
        chart(folder / "graph5.svg", "Модель 1.10  ·  Настройка регулятора",
              pid, [p["y"], pi["y"]])


if __name__ == "__main__":
    if sys.argv[1:] == ["--report"]:
        report()
    else:
        src, dst = sys.argv[1:] if len(sys.argv) == 3 else ("result.csv", "graph.svg")
        chart(dst, "Переходный процесс", read_csv(src))
