#pragma once
#include <cmath>

/**
 * @class StabilityCheck
 * @brief Проверка устойчивости для объектов управления (ЛР3).
 */
class StabilityCheck {
public:
    // Проверка для модели с задержкой
    static bool isStateDelayStable(double a1, double a2) {
        return (std::abs(a1) + std::abs(a2)) < 1.0;
    }

    // Проверка для метода Эйлера
    static bool isEulerStable(double a1, double a2, double dt, double y0) {
        double mult = 1.0 + dt * (-a1 - 2.0 * a2 * y0);
        return std::abs(mult) < 1.0;
    }
};