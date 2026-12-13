/**
 * @file models.cpp
 * @brief Реализация моделей объекта управления и функции симуляции.
 */

#include "models.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

// --- LinearModel ---

/**
 * @brief Конструктор линейной модели.
 * @param a1_ Коэффициент при @f$ y[\tau] @f$.
 * @param a2_ Коэффициент при @f$ y[\tau-1] @f$.
 * @param b_  Коэффициент усиления по управлению.
 */
LinearModel::LinearModel(double a1_, double a2_, double b_) : a1(a1_), a2(a2_), b(b_) {}

/**
 * @brief Выполняет один шаг линейной модели.
 * @param u Управляющее воздействие.
 * @return Новое состояние @f$ y[\tau+1] @f$.
 * @details Вычисляет @f$ y[\tau+1] = a_1 y[\tau] + a_2 y[\tau-1] + b\, u @f$,
 *          затем сдвигает историю состояний.
 */
double LinearModel::step(double u) {
    double y_next = a1 * y_curr + a2 * y_prev + b * u;
    y_prev = y_curr;
    y_curr = y_next;
    return y_curr;
}

/**
 * @brief Сбрасывает состояние линейной модели (y_prev = y_curr = 0).
 */
void LinearModel::reset() { y_prev = 0; y_curr = 0; }

/**
 * @brief Проверяет устойчивость линейной модели.
 *
 * Решает характеристическое уравнение @f$ z^2 - a_1 z - a_2 = 0 @f$:
 * - при @f$ D \ge 0 @f$ проверяет @f$ |z_1| < 1 @f$ и @f$ |z_2| < 1 @f$;
 * - при @f$ D < 0 @f$ проверяет модуль комплексных корней @f$ \sqrt{-a_2} < 1 @f$.
 *
 * @return true, если система устойчива, иначе false.
 */
bool LinearModel::isStable() const {
    double disc = a1 * a1 + 4 * a2;
    if (disc >= 0) {
        double z1 = (a1 + std::sqrt(disc)) / 2;
        double z2 = (a1 - std::sqrt(disc)) / 2;
        return std::fabs(z1) < 1 && std::fabs(z2) < 1;
    } else {
        return std::sqrt(-a2) < 1;
    }
}

// --- NonlinearModel ---

/**
 * @brief Конструктор нелинейной модели.
 * @param a_ Коэффициент при @f$ \tanh(y) @f$.
 * @param b_ Коэффициент усиления по @f$ u^3 @f$.
 */
NonlinearModel::NonlinearModel(double a_, double b_) : a(a_), b(b_) {}

/**
 * @brief Выполняет один шаг нелинейной модели.
 * @param u Управляющее воздействие.
 * @return Новое состояние.
 * @details Вычисляет @f$ y = a \tanh(y) + b\, u^3 @f$.
 */
double NonlinearModel::step(double u) {
    y_curr = a * std::tanh(y_curr) + b * u * u * u;
    return y_curr;
}

/**
 * @brief Сбрасывает состояние нелинейной модели (y_curr = 0).
 */
void NonlinearModel::reset() { y_curr = 0; }

// --- DifferentialModel ---

/**
 * @brief Конструктор дифференциальной модели.
 * @param b_  Коэффициент усиления по управлению.
 * @param dt_ Шаг интегрирования по времени.
 */
DifferentialModel::DifferentialModel(double b_, double dt_) : b(b_), dt(dt_) {}

/**
 * @brief Выполняет один шаг интегрирования методом Эйлера.
 * @param u Управляющее воздействие.
 * @return Новое состояние.
 * @details Вычисляет @f$ y \leftarrow y + b\, u\, dt @f$.
 */
double DifferentialModel::step(double u) {
    y_curr = y_curr + b * u * dt;
    return y_curr;
}

/**
 * @brief Сбрасывает состояние дифференциальной модели (y_curr = 0).
 */
void DifferentialModel::reset() { y_curr = 0; }

// --- runSimulation ---

/**
 * @brief Запускает симуляцию замкнутой системы с ПИД-регулятором.
 *
 * @param model    Указатель на объект управления.
 * @param pid      Указатель на ПИД-регулятор.
 * @param n        Количество шагов (Режим А) или максимальный лимит (Режим Б).
 * @param mode     Режим симуляции.
 * @param setpoint Уставка.
 * @param epsilon  Требуемая точность (Режим Б).
 * @param filename Имя файла для сохранения CSV.
 *
 * @details
 * Алгоритм:
 * 1. Открывает файл и настраивает формат вывода (fixed, 6 знаков).
 * 2. Сбрасывает модель и регулятор.
 * 3. Пишет заголовок CSV: `Step,u,y,error,setpoint`.
 * 4. В цикле до n шагов:
 *    - вычисляет ошибку @f$ e = \text{setpoint} - y @f$;
 *    - в режиме Б при @f$ |e| \le \varepsilon @f$ досрочно выходит;
 *    - получает управление @f$ u = \text{pid->calculate}(e, dt) @f$;
 *    - делает шаг модели @f$ y = \text{model->step}(u) @f$;
 *    - пишет строку в CSV.
 * 5. Выводит статус завершения в консоль и закрывает файл.
 *
 * @note Шаг времени для регулятора фиксирован dt = 1.0.
 * @warning Указатели model и pid должны быть ненулевыми.
 */
void runSimulation(Model* model, PIDController* pid, int n, SimulationMode mode, double setpoint, double epsilon, const std::string& filename) {
    std::ofstream fout(filename);
    fout << std::fixed << std::setprecision(6); //настройка формата вывода

    model->reset(); //используем указатель абстрактного родительского класса, т.к. он может хранить ссылку на любой класс-наследник
    pid->reset();   // Сбрасываем состояние регулятора перед новым запуском

    // Записываем заголовок таблицы в CSV
    fout << "Step,u,y,error,setpoint\n";

    double y = 0.0; // Начальное состояние объекта
    double dt = 1.0; // Шаг времени (для дискретных моделей можно взять 1.0)
    
    // Для дифференциальной модели шаг dt задается в конструкторе, 
    // но для ПИД-регулятора мы будем использовать условный шаг времени 1.0 или передавать его. 
    // Для простоты используем dt=1.0 для регулятора.

    int step_count = 0;
    bool settled = false;

    // Основной цикл симуляции
    while (step_count < n) {
        // 1. Вычисляем ошибку: разность между уставкой и текущим положением
        double error = setpoint - y;

        // 2. Если включен Режим Б, проверяем, достигли ли мы нужной точности
        if (mode == SimulationMode::ModeB_UntilSettled && std::fabs(error) <= epsilon) {
            settled = true;
            break; // Выходим из цикла досрочно
        }

        // 3. Получаем управляющее воздействие от ПИД-регулятора
        double u = pid->calculate(error, dt);

        // 4. Делаем шаг модели с новым управляющим воздействием
        y = model->step(u);

        // 5. Записываем результаты текущего шага в файл
        fout << step_count << "," << u << "," << y << "," << error << "," << setpoint << "\n";

        step_count++;
    }

    // Вывод информации о завершении в консоль
    std::cout << "\nSimulation finished. Results saved to " << filename << "\n";
    if (mode == SimulationMode::ModeB_UntilSettled) {
        if (settled) {
            std::cout << "Status: Settled regime reached at step " << step_count << "\n";
        } else {
            std::cout << "Status: Maximum number of steps reached without settling.\n";
        }
    } else {
        std::cout << "Status: Fixed number of steps completed.\n";
    }

    fout.close();
}