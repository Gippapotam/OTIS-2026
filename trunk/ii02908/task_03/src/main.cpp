/**
 * @file main.cpp
 * @brief Точка входа в программу симуляции системы ПИД-управления.
 *
 * Запрашивает у пользователя параметры регулятора, модель объекта,
 * режим симуляции и уставку, запускает расчёт, сохраняет результаты
 * в CSV и строит график через gnuplot.
 */

#include "models.h"
#include <iostream>
#include <cstdlib>
#include <limits>
#include <string>

using namespace std;

/**
 * @brief Безопасно считывает число типа double из стандартного ввода.
 *
 * При ошибке ввода очищает поток и запрашивает значение повторно.
 *
 * @param prompt Приглашение к вводу, выводимое перед чтением.
 * @return Корректно введённое число.
 */
double readDouble(const string& prompt) {
    double val;
    while (true) {
        cout << prompt;
        if (cin >> val) return val;
        cout << "Invalid input. Please enter a number.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

/**
 * @brief Безопасно считывает целое число из стандартного ввода.
 *
 * При ошибке ввода очищает поток и запрашивает значение повторно.
 *
 * @param prompt Приглашение к вводу, выводимое перед чтением.
 * @return Корректно введённое целое число.
 */
int readInt(const string& prompt) {
    int val;
    while (true) {
        cout << prompt;
        if (cin >> val) return val;
        cout << "Invalid input. Please enter an integer.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

/**
 * @brief Главная функция: интерфейс пользователя и запуск симуляции.
 *
 * Последовательность действий:
 * 1. Выбор модели (линейная / нелинейная / дифференциальная).
 * 2. Ввод коэффициентов ПИД и пределов управления.
 * 3. Выбор режима симуляции (фиксированное число шагов / до точности).
 * 4. Ввод уставки и параметров выбранной модели.
 * 5. Запуск runSimulation().
 * 6. Вызов gnuplot для построения графика по CSV.
 *
 * @return 0 при успешном завершении, 1 при некорректном числе итераций.
 *
 * @warning Путь к gnuplot жёстко прописан в коде
 *          (`C:\Program Files\gnuplot\bin\gnuplot.exe`).
 */
int main() {
    short option = 0;
    const string csvFilename = "result.csv"; // Универсальное имя файла

    cout << "====================================\n";
    cout << "   PID CONTROL SYSTEM SIMULATION\n";
    cout << "====================================\n";

    cout << "choose your model:\n\n1. linear\n2. nonlinear\n3. differential\n";
    while (option < 1 || option > 3) {
        cout << "\nyour choice: "; cin >> option;
    }

    // --- Ввод параметров ПИД-регулятора ---
    cout << "\n--- PID Configuration ---\n";
    double kp = readDouble("Enter Kp (proportional): ");
    double ki = readDouble("Enter Ki (integral): ");
    double kd = readDouble("Enter Kd (derivative): ");
    double u_min = readDouble("Enter minimum control limit (u_min): ");
    double u_max = readDouble("Enter maximum control limit (u_max): ");
    
    PIDController pid(kp, ki, kd, u_min, u_max);

    // --- Выбор режима симуляции ---
    cout << "\n--- Simulation Mode ---\n";
    cout << "1. Mode A: Fixed number of steps\n";
    cout << "2. Mode B: Until error is less than epsilon\n";
    int modeChoice = readInt("Choose mode (1-2): ");

    SimulationMode mode;
    int n = 0;
    double epsilon = 0.0;

    if (modeChoice == 1) {
        mode = SimulationMode::ModeA_FixedSteps;
        n = readInt("Enter number of iterations: ");
        if (n <= 0) { cout << "Wrong value"; exit(1); }
    } else {
        mode = SimulationMode::ModeB_UntilSettled;
        n = readInt("Enter maximum number of iterations (safety limit): ");
        epsilon = readDouble("Enter required accuracy (epsilon): ");
    }

    double setpoint = readDouble("Enter setpoint (target value): ");

    // --- Запуск симуляции в зависимости от выбранной модели ---
    if (option == 1) {
        double a = readDouble("Enter linear coefficient a1: ");
        double b = readDouble("Enter linear coefficient a2: ");
        double c = readDouble("Enter linear coefficient b: ");

        LinearModel lin(a, b, c);
        if (!lin.isStable()) {
            cout << "\nWarning: Divergent process (system may be unstable)\n";
        }
        runSimulation(&lin, &pid, n, mode, setpoint, epsilon, csvFilename);

    } else if (option == 2) {
        double a = readDouble("Enter nonlinear coefficient a: ");
        double b = readDouble("Enter nonlinear coefficient b: ");

        NonlinearModel nonlin(a, b);
        runSimulation(&nonlin, &pid, n, mode, setpoint, epsilon, csvFilename);

    } else if (option == 3) {
        double b = readDouble("Enter differential coefficient b: ");
        double t = readDouble("Enter differential dt (time step): ");

        DifferentialModel dif(b, t);
        runSimulation(&dif, &pid, n, mode, setpoint, epsilon, csvFilename);
    }

    // ============================================================
    // БЛОК ВИЗУАЛИЗАЦИИ (Вызов gnuplot)
    // ============================================================
    cout << "\nGenerating plots using gnuplot...\n";

    // Жёсткий путь к gnuplot, прописанный в комментариях.
    // Сырая строка R"()" избавляет от экранирования обратных слэшей.
    string finalCommand =
        R"("C:\Program Files\gnuplot\bin\gnuplot.exe" plot.gp)";

    if (int result = system(finalCommand.c_str()); result == 0) {
    cout << "Plots successfully generated.\n";
    system("plot.png");
    } else {
        cout << "Error: Could not run gnuplot. Check the path in main.cpp.\n";
    }

    return 0;
}
