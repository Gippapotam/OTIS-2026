/** @file
 *  @brief Диалог с пользователем, выбор объекта и сохранение таблицы.
 *  @mainpage Управление температурой объекта
 *  Программа сравнивает заданную и текущую температуры, затем подаёт сигнал
 *  PIDController::update() на вход Model::next(). Модель 1.10 хранит два
 *  предыдущих воздействия, 2.5 учитывает насыщение, 3.10 использует метод Эйлера.
 *  Функция simulate() выполняет заданное число шагов или проверяет допуск
 *  до каждого нового воздействия. См. Experiment, Sample и writeCSV().
 */
#include "simulation.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>

/// Читает одно число. Пустая строка выбирает предложенное значение.
template<class T>
T ask(const std::string& prompt, T preset, T low, T high) {
    while (true) {
        std::cout << prompt << " [" << preset << "]  ";
        std::string line;
        if (!std::getline(std::cin, line))
            throw std::ios_base::failure("Ввод завершён до начала расчёта");
        if (line.empty()) return preset;
        std::replace(line.begin(), line.end(), ',', '.');
        std::istringstream input(line);
        T number;
        if (char extra{}; (input >> number) && !(input >> extra) && std::isfinite(number)
            && number >= low && number <= high)
            return number;
        std::cout << "Введите число от " << low << " до " << high << ".\n";
    }
}

/// Выбирает задание и условие остановки с учётом диапазона модели.
static Experiment readExperiment(int type) {
    Experiment exp;
    if (type == 2) {
        exp.target = 0.5;
        exp.epsilon = 0.001;
    }
    if (type == 3) exp.steps = 80;
    exp.target = ask("Заданная температура, °C", exp.target, -1e6, 1e6);
    if (ask("Режим 1 — заданное число шагов, 2 — до точности", 1, 1, 2) == 1) {
        exp.steps = ask("Число шагов", exp.steps, 1, 100000);
    } else {
        exp.mode = Mode::UntilTolerance;
        exp.epsilon = ask("Допустимая ошибка, °C", exp.epsilon, 1e-12, 1e6);
        exp.steps = 10000;
    }
    return exp;
}

/// Сохраняет таблицу и проверяет запись после закрытия файла.
static void saveResults(const std::vector<Sample>& rows) {
    std::ofstream file("result.csv");
    if (!file) throw std::ios_base::failure("Не удалось открыть result.csv");
    writeCSV(file, rows);
    file.close();
    if (!file) throw std::ios_base::failure("Ошибка записи result.csv");
}

/// Возвращает обозначение модели по номеру из меню.
static const char* modelName(int type) {
    if (type == 1) return "1.10";
    if (type == 2) return "2.5";
    return "3.10";
}

/// Выводит выбранный режим, измерения и причину завершения расчёта.
static void printResults(int type, const Experiment& exp, const std::vector<Sample>& rows) {
    std::cout << "\n";
    std::cout << (exp.mode == Mode::Fixed ? "Режим А" : "Режим Б")
              << "   |   Модель " << modelName(type)
              << std::fixed << std::setprecision(6);
    if (exp.mode == Mode::Fixed) std::cout << "   |   Число шагов " << exp.steps;
    else std::cout << "   |   Допуск " << std::defaultfloat << exp.epsilon << " °C";
    std::cout << '\n';
    printTable(std::cout, rows);
    const Sample& last = rows.back();
    if (exp.mode == Mode::UntilTolerance) {
        if (std::abs(last.e) < exp.epsilon) std::cout << "Заданная точность достигнута.\n";
        else std::cout << "Достигнут лимит шагов. Заданная точность не достигнута.\n";
    }
    std::cout << "Выполнено шагов — " << last.k << ". Итоговая температура "
              << std::fixed << std::setprecision(6) << last.y << " °C.\n"
              << "Абсолютная ошибка " << std::abs(last.e) << " °C.\n"
              << "Таблица сохранена в result.csv\n";
}

/// Считывает настройки регулятора и проверяет границы сигнала.
static void readControllerSettings(PIDSettings& p) {
    p.dt = ask("Шаг времени dt", p.dt, 1e-9, 1e6);
    p.kp = ask("Kp", p.kp, -1e6, 1e6);
    p.ki = ask("Ki", p.ki, -1e6, 1e6);
    p.kd = ask("Kd", p.kd, -1e6, 1e6);
    p.uMin = ask("Нижний предел u", p.uMin, -1e6, 0.0);
    do {
        p.uMax = ask("Верхний предел u", p.uMax, 0.0, 1e6);
        if (p.uMax <= p.uMin) std::cout << "Верхний предел должен быть больше нижнего.\n";
    } while (p.uMax <= p.uMin);
}

/// Запрашивает модель, режим остановки и при необходимости коэффициенты.
int main() {
    try {
        std::cout << "\nОТИС • Лабораторная работа № 3 • Вариант 25\n"
                  << "Enter оставляет число в скобках.\n"
                  << "1. Модель 1.10 — задержка входа на два шага\n"
                  << "2. Модель 2.5  — нелинейное преобразование входа\n"
                  << "3. Модель 3.10 — метод Эйлера\n";
        int type = ask("Выберите модель", 1, 1, 3);
        PIDSettings p;
        double a = 0.5;
        double b = 0.4;
        double b2 = 0.1;
        double y0 = 0;
        if (type == 2) {
            p = {0.8, 1.0, 0.1, 1};
            std::cout << "При стандартных a и b предел температуры по модулю равен 0,8 °C.\n";
        }
        if (type == 3) {
            a = 1;
            b = 0.5;
            p = {1.5, 1.5, 0.05, 0.1};
        }
        const Experiment exp = readExperiment(type);
        std::cout << "Kp = " << p.kp << "   Ki = " << p.ki << "   Kd = " << p.kd
                  << "   dt = " << p.dt << "   -100 ≤ u ≤ 100\n";
        if (ask("Настройки 1 — оставить, 2 — изменить", 1, 1, 2) == 2) {
            a = ask(type == 1 ? "a1" : "a", a, -1e6, 1e6);
            b = ask(type == 1 ? "b1" : "b", b, -1e6, 1e6);
            if (type == 1) b2 = ask("b2", b2, -1e6, 1e6);
            y0 = ask("Начальная температура", y0, -1e6, 1e6);
            readControllerSettings(p);
        }

        std::unique_ptr<Model> model;
        if (type == 1) model = std::make_unique<Model1_10>(a, b, b2, y0);
        if (type == 2) model = std::make_unique<Model2_5>(a, b, y0);
        if (type == 3) model = std::make_unique<Model3_10>(a, b, p.dt, y0);
        if (std::abs(model->pole()) >= 1) {
            std::cout << "Внимание! У объекта без регулятора отклонение не затухает.\n";
            if (ask("Продолжить расчёт? 1 — да, 2 — нет", 2, 1, 2) == 2) return 0;
        }
        auto rows = simulate(*model, p, exp);
        saveResults(rows);
        printResults(type, exp, rows);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка. " << error.what() << '\n';
        return 1;
    }
}
