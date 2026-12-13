#include <iostream>
#include <cstdlib>
#include <memory>
#include <string>
#include <limits>
#include <cmath>
#include <clocale>
#include <exception>

#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

using namespace std;

// ============================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ВВОДА
// ============================================================
double readDouble(const string& message)
{
    double value = 0.0;
    while (true)
    {
        cout << message;
        cin >> value;
        if (cin && isfinite(value))
        {
            return value;
        }
        cout << "Ошибка! Введите корректное конечное число.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int readInt(const string& message)
{
    int value = 0;
    while (true)
    {
        cout << message;
        cin >> value;
        if (cin)
        {
            return value;
        }
        cout << "Ошибка! Введите целое число.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// ============================================================
// ГЛАВНАЯ ФУНКЦИЯ
// ============================================================
int main()
{
    setlocale(LC_ALL, "");

    try
    {
        cout << "====================================\n";
        cout << "    PID CONTROL SYSTEM - TASK 3\n";
        cout << "====================================\n";

        // 1. Выбор математической модели
        cout << "\n====================================\n";
        cout << "       MODEL SELECTION\n";
        cout << "====================================\n";
        cout << "1. Model 1.10 - Linear model with delay\n";
        cout << "2. Model 2.4  - Nonlinear model\n";
        cout << "3. Model 3.8  - Differential equation\n";

        int modelChoice = readInt("Choose model (1-3): ");
        while (modelChoice < 1 || modelChoice > 3)
        {
            cout << "Invalid choice. Select 1, 2 or 3.\n";
            modelChoice = readInt("Choose model (1-3): ");
        }

        unique_ptr<Model> model = nullptr;
        if (modelChoice == 1)
        {
            cout << "\nParameters of Model 1.10:\n";
            const double a1 = readDouble("Enter a1: ");
            const double b1 = readDouble("Enter b1: ");
            const double b2 = readDouble("Enter b2: ");
            model = make_unique<Model1_10>(a1, b1, b2);
        }
        else if (modelChoice == 2)
        {
            cout << "\nParameters of Model 2.4:\n";
            const double a = readDouble("Enter a: ");
            const double b = readDouble("Enter b: ");
            model = make_unique<Model2_4>(a, b);
        }
        else
        {
            cout << "\nParameters of Model 3.8:\n";
            const double a1 = readDouble("Enter a1: ");
            const double a2 = readDouble("Enter a2: ");
            const double b = readDouble("Enter b: ");
            model = make_unique<Model3_8>(a1, a2, b);
        }

        cout << "\nSelected model: " << model->getName() << "\n";

        // 2. Настройка PID-регулятора
        cout << "\n====================================\n";
        cout << "       PID CONFIGURATION\n";
        cout << "====================================\n";
        const double kp = readDouble("Enter Kp: ");
        const double ki = readDouble("Enter Ki: ");
        const double kd = readDouble("Enter Kd: ");

        cout << "\nControl signal limits:\n";
        const double minOutput = readDouble("Enter minimum output: ");
        const double maxOutput = readDouble("Enter maximum output: ");

        PIDController pid(kp, ki, kd, minOutput, maxOutput);

        // 3. Настройка параметров моделирования
        cout << "\n====================================\n";
        cout << "      SIMULATION CONFIGURATION\n";
        cout << "====================================\n";
        cout << "1. Fixed number of steps (Mode A)\n";
        cout << "2. Until required accuracy (Mode B)\n";

        int modeChoice = readInt("Choose simulation mode (1-2): ");
        while (modeChoice != 1 && modeChoice != 2)
        {
            cout << "Invalid choice. Select 1 or 2.\n";
            modeChoice = readInt("Choose simulation mode (1-2): ");
        }

        SimulationConfig config;
        if (modeChoice == 1)
        {
            config.mode = SimulationMode::FixedSteps;
            config.steps = readInt("Enter number of simulation steps: ");
        }
        else
        {
            config.mode = SimulationMode::UntilSettled;
            config.epsilon = readDouble("Enter required accuracy epsilon: ");
            config.maxSteps = readInt("Enter maximum number of steps: ");
        }

        cout << "\nInitial conditions:\n";
        config.setpoint = readDouble("Enter setpoint: ");
        config.initialY = readDouble("Enter initial output value: ");
        config.dt = readDouble("Enter time step dt: ");

        // 4. Запуск моделирования
        cout << "\nStarting simulation...\n";
        const SimulationResult result = runSimulation(*model, pid, config);

        // 5. Вывод результатов
        printSimulationResults(result);

        // 6. Сохранение в CSV и построение графиков
        cout << "\n====================================\n";
        cout << "       OUTPUT FILE SELECTION\n";
        cout << "====================================\n";
        cout << "1. result.csv\n";
        cout << "2. simulation.csv\n";
        cout << "3. output.csv\n";

        int fileChoice = readInt("Choose output file (1-3): ");
        while (fileChoice < 1 || fileChoice > 3)
        {
            cout << "Invalid choice. Select 1, 2 or 3.\n";
            fileChoice = readInt("Choose output file (1-3): ");
        }

        // Имя файла и команда — строковые литералы.
        // Введённое пользователем число влияет только на выбор ветки,
        // но не попадает в содержимое строк, передаваемых в файловые
        // операции, системный вызов и вывод в консоль.
        const char* csvFileName = "result.csv";
        const char* plotCommand = "python plot_results.py result.csv";

        if (fileChoice == 2)
        {
            csvFileName = "simulation.csv";
            plotCommand = "python plot_results.py simulation.csv";
        }
        else if (fileChoice == 3)
        {
            csvFileName = "output.csv";
            plotCommand = "python plot_results.py output.csv";
        }

        if (exportSimulationCSV(result, csvFileName))
        {
            cout << "[OK] Results successfully saved to " << csvFileName << "\n";
            cout << "[INFO] Generating plot automatically...\n";

            const int ret = std::system(plotCommand);
            if (ret != 0)
            {
                cout << "[WARNING] Failed to run Python plot script.\n";
                cout << "Make sure Python is installed and added to PATH, "
                    << "and 'matplotlib' is installed.\n";
                cout << "You can still plot it manually later by running: "
                    << plotCommand << "\n";
            }
        }
        else
        {
            cout << "[ERROR] Could not create CSV file.\n";
        }

        cout << "\nSimulation completed successfully.\n";
    }
    catch (const exception& e)
    {
        cerr << "\nPROGRAM ERROR: " << e.what() << "\n";
        return 1;
    }

    return 0;
}