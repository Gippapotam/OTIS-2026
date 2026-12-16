#!/usr/bin/env python3
"""Графики по CSV. Требуется только стандартная библиотека Python 3."""
import csv
import math
import subprocess
import sys
import tempfile
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent
RESULT_CSV = "result.csv"
TARGET = "Задание"
LEFT, RIGHT = 112, 956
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


class Canvas:
    """Элементы одного SVG без общего состояния между графиками."""

    def __init__(self, n):
        self.n = n
        self.svg = [
            '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="650" viewBox="0 0 1000 650">',
            '<rect width="1000" height="650" fill="white"/>',
            '<g font-family="Arial,DejaVu Sans,sans-serif">',
        ]

    def text(self, x, y, value, size=16, color=INK, anchor="start", bold=False):
        self.svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
                        f'text-anchor="{anchor}" font-weight="{700 if bold else 400}">{escape(value)}</text>')

    def line(self, x1, y1, x2, y2, color, width=1, style=""):
        self.svg.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" '
                        f'stroke="{color}" stroke-width="{width}" {style}/>')

    def x(self, k):
        return round(LEFT + k * (RIGHT - LEFT) / max(self.n, 1), 2)

    def curve(self, values, y, color, dash, control):
        points = []
        for k, val in enumerate(values):
            if val is None:
                continue
            px, py = self.x(k), y(val)
            points.append(f"{px},{py}")
            if control:
                points.append(f"{self.x(k+1)},{py}")
            elif not dash and (self.n <= 35 or k == self.n):
                self.svg.append(f'<circle cx="{px}" cy="{py}" r="3.4" fill="{color}"/>')
        self.svg.append(f'<polyline points="{" ".join(points)}" fill="none" stroke="{color}" '
                        f'stroke-width="2.8" stroke-linejoin="round" {dash}/>')

    def panel(self, top, height, caption, series, control=False):
        bottom = top + height
        self.text(40, top - 19, caption, 18, bold=True)
        values = [v for _, ys, _ in series for v in ys if v is not None]
        if not values:
            self.text(LEFT, top + 60, "Начальное значение уже в допуске. Воздействие не подавалось.")
            return
        low, high, step = scale(values)

        def y(v):
            return round(bottom - (v / step - low) * height / (high - low), 2)

        for i in range(low, high + 1):
            pos = bottom - (i - low) * height / (high - low)
            self.line(LEFT, pos, RIGHT, pos, "#dce4ec" if i else "#adbccc")
            self.text(LEFT - 12, pos + 5, number(i * step), 15, "#506477", "end")
        for k in sorted({round(self.n * i / 6) for i in range(7)}):
            self.line(self.x(k), top, self.x(k), bottom, "#e2eaf1")
            self.text(self.x(k), bottom + 22, str(k), 15, "#506477", "middle")
        for idx, (name, ys, color) in enumerate(series):
            dash = 'stroke-dasharray="8 5"' if name == TARGET else ""
            pos = 958 - 147 * (len(series) - idx)
            self.line(pos, top - 25, pos + 27, top - 25, color, 3, dash)
            self.text(pos + 36, top - 19, name, 16, color)
            self.curve(ys, y, color, dash, control)


def chart(title, data, comparison=None):
    """Возвращает SVG. Функция построения не открывает файлы."""
    n = len(data["k"]) - 1
    w = data["w"][0]
    canvas = Canvas(n)
    canvas.text(40, 42, title, 26, bold=True)
    canvas.text(955, 42, f"{TARGET} {number(w)} °C", 19, GREEN, "end", True)
    canvas.line(40, 63, 960, 63, "#ccd8e2")
    target = (TARGET, data["w"], GREEN)
    if comparison:
        series = [("П", comparison[0], "#745683"), ("ПИ", comparison[1], RED),
                  ("ПИД", data["y"], BLUE)]
        canvas.panel(120, 202, "Температура, °C", series + [target])
        errors = [(name, [w - v if k >= 3 else None for k, v in enumerate(ys)], color)
                  for name, ys, color in series[1:]]
        canvas.panel(414, 166, "Ошибка e = w − y, °C", errors + [(TARGET, [0] * (n + 1), GREEN)])
    else:
        canvas.panel(120, 202, "Температура, °C", [("Выход y", data["y"], BLUE), target])
        canvas.panel(414, 166, "Управляющий сигнал", [("Сигнал u", data["u"], RED)], True)
    canvas.text(535, 635, "Номер шага k", 17, INK, "middle")
    return "\n".join(canvas.svg + ["</g></svg>"])


def report():
    """Запускает программу в отдельной папке, сохраняя пользовательский CSV."""
    exe = ROOT / "build/src/ii02920_task03"
    folder = ROOT / "doc/Screenshots"
    folder.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        def run(inputs):
            subprocess.run([str(exe)], input=inputs, cwd=tmp, check=True,
                           text=True, stdout=subprocess.DEVNULL)
            return read_csv(Path(tmp) / RESULT_CSV)

        for i, (model, goal, steps, label) in enumerate(
                [(1, 10, 30, "1.10"), (1, 30, 30, "1.10"),
                 (2, 0.5, 30, "2.5"), (3, 10, 80, "3.10")], 1):
            data = run(f"{model}\n{goal}\n1\n{steps}\n1\n")
            if i == 1:
                (ROOT / "doc" / RESULT_CSV).write_bytes((Path(tmp) / RESULT_CSV).read_bytes())
            svg = chart(f"Модель {label}  ·  ПИД-регулирование", data)
            (folder / f"graph{i}.svg").write_text(svg, encoding="utf-8")
            print(f"Модель {label}   w = {goal}   y({steps}) = {data['y'][-1]:.8f}")
        params = "1\n10\n1\n15\n2\n0.5\n0.4\n0.1\n0\n1\n0.6\n"
        p, pi, pid = [run(params + f"{ki}\n{kd}\n-100\n100\n")
                      for ki, kd in [(0, 0), (0.5, 0), (0.5, 0.1)]]
        svg = chart("Модель 1.10  ·  Настройка регулятора", pid, [p["y"], pi["y"]])
        (folder / "graph5.svg").write_text(svg, encoding="utf-8")


if __name__ == "__main__":
    if sys.argv[1:] == ["--report"]:
        report()
    elif len(sys.argv) == 1:
        result = chart("Переходный процесс", read_csv(ROOT / RESULT_CSV))
        (ROOT / "graph.svg").write_text(result, encoding="utf-8")
    else:
        raise SystemExit("Использование: python3 plot.py [--report]")
