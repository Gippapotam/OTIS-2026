/** @file
 *  @brief Дискретный регулятор в форме приращений.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

/// Параметры регулятора и пределы исполнительного устройства.
struct PIDSettings {
    double kp = 0.6;    ///< Пропорциональный коэффициент.
    double ki = 0.5;    ///< Интегральный коэффициент.
    double kd = 0.1;    ///< Дифференциальный коэффициент.
    double dt = 1;      ///< Длительность одного шага.
    double uMin = -100; ///< Нижний предел управления.
    double uMax = 100;  ///< Верхний предел управления.
};

/// Регулятор хранит два предыдущих значения ошибки и фактически поданный сигнал.
class PIDController {
    PIDSettings p;
    double e1 = 0;
    double e2 = 0;
    double u = 0;
public:
    /// Проверяет конечность параметров, шаг и порядок границ.
    explicit PIDController(const PIDSettings& settings) : p(settings) {
        if (!std::isfinite(p.kp) || !std::isfinite(p.ki) || !std::isfinite(p.kd) ||
            !std::isfinite(p.dt) || p.dt <= 0 || !std::isfinite(p.uMin) ||
            !std::isfinite(p.uMax) || p.uMin >= p.uMax)
            throw std::invalid_argument("Проверьте параметры ПИД и границы управления");
    }

    /** @brief Вычисляет приращение и ограничивает итоговое управление.
     *  @param e Разность заданной и текущей температур на шаге k.
     *  @return Сигнал u(k) для перехода к следующему состоянию.
     */
    double update(double e) {
        double du = p.kp * (e - e1) + p.ki * e * p.dt
                  + (p.kd / p.dt) * (e - 2 * e1 + e2);
        if (!std::isfinite(u + du))
            throw std::overflow_error("Переполнение при расчёте управления");
        u = std::clamp(u + du, p.uMin, p.uMax);
        e2 = e1;
        e1 = e;
        return u;
    }

    /// Сбрасывает историю перед повторным запуском.
    void reset() {
        e1 = 0;
        e2 = 0;
        u = 0;
    }
};
