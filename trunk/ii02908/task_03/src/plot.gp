# plot.gp
# Универсальный скрипт для построения графиков ПИД-регулятора
# Читает result.csv, сохраняет plot.png
# Формат CSV: Step, u, y, error, setpoint

set terminal pngcairo size 1000,800 enhanced font 'Arial,12'
set output 'plot.png'
set datafile separator ","

filename = 'result.csv'

# Настраиваем заголовок всего графика
set multiplot layout 3,1 title "PID Simulation"

# --- График 1: Переходный процесс (Выход y и Уставка setpoint) ---
set title "Transient Process (Output vs Setpoint)"
set ylabel "Value"
set xlabel "Step"
# Строим y (3-й столбец) и setpoint (5-й столбец)
plot filename using 1:3 with lines lw 2 lc rgb "blue" title "Output (y)", \
     filename using 1:5 with lines lw 2 dt 2 lc rgb "red" title "Setpoint"

# --- График 2: Управляющее воздействие (u) ---
set title "Control Signal (u)"
set ylabel "u"
set xlabel "Step"
# Строим u (2-й столбец)
plot filename using 1:2 with lines lw 2 lc rgb "green" title "Control (u)"

# --- График 3: Ошибка регулирования (error) ---
set title "Control Error (e = setpoint - y)"
set ylabel "Error"
set xlabel "Step"
# Строим error (4-й столбец)
plot filename using 1:4 with lines lw 2 lc rgb "purple" title "Error"

unset multiplot