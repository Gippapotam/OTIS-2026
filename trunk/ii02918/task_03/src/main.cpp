#include <iostream>
#include <iomanip>
#include <memory>
#include <vector>
#include <fstream>
#include <string>
#include <cstdlib>
#include <limits>
#include <windows.h>

#include "Simulation.h"
#include "StateDelayModel.h"
#include "SaturationModel.h"
#include "QuadraticDecayODE.h"

// Функции безопасного ввода
int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            return value;
        }
        std::cout << "  [ОШИБКА] Введите целое число!\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

double readDouble(const std::string& prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            return value;
        }
        std::cout << "  [ОШИБКА] Введите число!\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "==================================================\n";
    std::cout << "   Моделирование САУ с ПИД-регулятором (ЛР №3)\n";
    std::cout << "   Студент: ii02918\n";
    std::cout << "==================================================\n\n";

    // 1. Выбор объекта управления
    std::cout << "--- ШАГ 1: ВЫБОР ОБЪЕКТА УПРАВЛЕНИЯ ---\n";
    std::cout << "  [1] Модель 1.5 (С задержкой)\n";
    std::cout << "  [2] Модель 2.2 (С насыщением)\n";
    std::cout << "  [3] Модель 3.8 (Квадратичное затухание)\n";
    int plant_choice = readInt("Ваш выбор (1-3): ");

    std::unique_ptr<ControlModel> plant;
    if (plant_choice == 1) plant = std::make_unique<DelayPlant>(0.4, 0.3, 1.0, 1);
    else if (plant_choice == 2) plant = std::make_unique<SatPlant>(0.5, 1.0, -10.0, 10.0);
    else if (plant_choice == 3) plant = std::make_unique<QuadraticPlant>(0.5, 0.1, 1.0, 0.1);
    else {
        std::cerr << "Неверный выбор модели! Завершение.\n";
        return 1;
    }

    // 2. Ввод коэффициентов ПИД
    std::cout << "\n--- ШАГ 2: КОЭФФИЦИЕНТЫ ПИД-РЕГУЛЯТОРА ---\n";
    double kp = readDouble("  Kp (Пропорциональный): ");
    double ki = readDouble("  Ki (Интегральный):     ");
    double kd = readDouble("  Kd (Дифференциальный): ");
    double t0 = readDouble("  T0 (Шаг времени):      ");

    // 3. Выбор режима симуляции
    std::cout << "\n--- ШАГ 3: РЕЖИМ СИМУЛЯЦИИ ---\n";
    std::cout << "  [1] Режим А: Фиксированное число шагов (n)\n";
    std::cout << "  [2] Режим Б: До достижения ошибки < epsilon\n";
    int mode = readInt("Ваш выбор (1-2): ");

    // 4. Ввод уставки и параметров режима
    std::cout << "\n--- ШАГ 4: ПАРАМЕТРЫ СИМУЛЯЦИИ ---\n";
    double setpoint = readDouble("  Уставка w (желаемая температура): ");

    int n = 0;
    double eps = 0.0;
    if (mode == 1) {
        n = readInt("  Количество шагов n: ");
    } else {
        eps = readDouble("  Допустимая ошибка epsilon: ");
    }

    // 5. Создание симуляции
    Simulation sim(std::move(plant), kp, ki, kd, t0);
    std::vector<SimulationStep> results;

    if (mode == 1) {
        results = sim.runFixed(n, setpoint);
    } else {
        results = sim.runUntilSteady(eps, setpoint);
    }

    // 6. Вывод результатов в консоль (таблица)
    std::cout << "\n======================================================================\n";
    std::cout << "                        РЕЗУЛЬТАТЫ СИМУЛЯЦИИ\n";
    std::cout << "======================================================================\n";
    
    std::cout << std::setw(6)  << "Шаг"
              << std::setw(15) << "Уставка"
              << std::setw(15) << "Выход (y)"
              << std::setw(15) << "Ошибка (e)"
              << std::setw(18) << "Управление (u)" << "\n";
    std::cout << "----------------------------------------------------------------------\n";

    std::ofstream csv("result.csv");
    csv << "tau,setpoint,output,error,control\n";

    for (const auto& step : results) {
        std::cout << std::setw(6)  << step.tau
                  << std::setw(15) << std::fixed << std::setprecision(3) << step.setpoint
                  << std::setw(15) << std::fixed << std::setprecision(3) << step.output
                  << std::setw(15) << std::fixed << std::setprecision(3) << step.error
                  << std::setw(18) << std::fixed << std::setprecision(3) << step.control << "\n";
        
        csv << step.tau << "," << step.setpoint << "," << step.output << ","
            << step.error << "," << step.control << "\n";
    }
    csv.close();

    std::cout << "----------------------------------------------------------------------\n";
    std::cout << "Результаты сохранены в result.csv\n";

    // 7. Автоматическое построение графика
    std::cout << "Генерация графика...\n";
    const std::string cmd = "python ../plot_results.py result.csv result_plot.png";
    
    if (std::system(cmd.c_str()) == 0) { // NOSONAR
        std::cout << "[OK] График сгенерирован. Открытие...\n";
        std::system("start result_plot.png"); // NOSONAR
    } else {
        std::cout << "[ВНИМАНИЕ] Не удалось построить график (проверьте Python).\n";
    }

    std::cout << "Готово.\n";
    return 0;
}