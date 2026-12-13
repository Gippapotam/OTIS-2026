/**
 * @file pid.cpp
 * @brief Реализация класса цифрового ПИД-регулятора.
 */

#include "pid.h"
#include <algorithm> // Для std::max и std::min

/**
 * @brief Конструктор ПИД-регулятора.
 * @param kp  Пропорциональный коэффициент.
 * @param ki  Интегральный коэффициент.
 * @param kd  Дифференциальный коэффициент.
 * @param min Минимальное значение управления.
 * @param max Максимальное значение управления.
 * @see PIDController::reset()
 */
PIDController::PIDController(double kp, double ki, double kd, double min, double max) 
    : Kp(kp), Ki(ki), Kd(kd), u_min(min), u_max(max) { 
}

/**
 * @brief Сбрасывает внутреннее состояние регулятора.
 *
 * Обнуляет prev_error, prev_error2 и prev_u. Коэффициенты и пределы
 * сохраняются.
 */
void PIDController::reset() {
    prev_error = 0.0;
    prev_error2 = 0.0;
    prev_u = 0.0;
}

/**
 * @brief Вычисляет новое управляющее воздействие (инкрементальный алгоритм).
 *
 * @param error Текущая ошибка @f$ e(k) @f$.
 * @param dt    Шаг времени @f$ dt > 0 @f$.
 * @return Новое управляющее воздействие, ограниченное [u_min, u_max].
 *
 * @details
 * 1. @f$ \Delta P = K_p (e(k) - e(k-1)) @f$
 * 2. @f$ \Delta I = K_i e(k) dt @f$
 * 3. @f$ \Delta D = \frac{K_d}{dt}(e(k) - 2e(k-1) + e(k-2)) @f$
 * 4. @f$ \Delta u = \Delta P + \Delta I + \Delta D @f$
 * 5. Anti-windup: если новое @f$ u @f$ выходит за предел и @f$ \Delta I @f$
 *    толкает его дальше — @f$ \Delta I @f$ вычитается из @f$ \Delta u @f$.
 * 6. Ограничение результата в [u_min, u_max].
 * 7. Обновление истории: prev_error2 = prev_error, prev_error = error, prev_u = new_u.
 *
 * @warning При dt = 0 возможно деление на ноль в дифференциальной части.
 */
double PIDController::calculate(double error, double dt) {
    // 1. Вычисляем приращение для пропорциональной части (разность текущей и предыдущей ошибки)
    double deltaP = Kp * (error - prev_error);

    // 2. Вычисляем приращение для интегральной части (текущая ошибка * шаг времени)
    double deltaI = Ki * error * dt;

    // 3. Вычисляем приращение для дифференциальной части (вторая разность ошибок)
    double deltaD = (Kd / dt) * (error - 2.0 * prev_error + prev_error2);

    // 4. Суммарное приращение
    double deltaU = deltaP + deltaI + deltaD;

    // Предварительное новое управляющее воздействие
    double new_u = prev_u + deltaU;

    // 5. Anti-windup (защита от насыщения). 
    // Если мы уперлись в предел, но приращение пытается толкнуть нас еще дальше - обнуляем интегральную часть.
    if ((new_u > u_max && deltaI > 0) || (new_u < u_min && deltaI < 0)) {
        deltaU -= deltaI; // Убираем интегральную составляющую из приращения
        new_u = prev_u + deltaU;
    }

    // 6. Ограничиваем управляющее воздействие физическими пределами
    new_u = std::max(u_min, std::min(u_max, new_u));

    // 7. Сохраняем историю для следующего шага
    prev_error2 = prev_error;
    prev_error = error;
    prev_u = new_u;

    return new_u;
}
