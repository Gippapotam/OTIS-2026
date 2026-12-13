#pragma once

/**
 * @file PIDController.h
 * @brief Реализация дискретного ПИД-регулятора.
 * @author Пархоц В.В.
 * @date 2026
 */

/**
 * @class PIDController
 * @brief Класс, реализующий дискретный ПИД-регулятор (инкрементная форма).
 */
class PIDController {
private:
    double Kp; ///< Пропорциональный коэффициент
    double Ki; ///< Интегральный коэффициент
    double Kd; ///< Дифференциальный коэффициент
    double T0; ///< Шаг квантования по времени

    double u_prev;   ///< Предыдущее значение управляющего воздействия
    double e_prev;   ///< Ошибка на предыдущем шаге (e[k-1])
    double e_prev2;  ///< Ошибка на шаге (e[k-2])

    double u_min; ///< Минимальное значение управляющего сигнала
    double u_max; ///< Максимальное значение управляющего сигнала

public:
    /**
     * @brief Конструктор ПИД-регулятора.
     * @param kp Пропорциональный коэффициент
     * @param ki Интегральный коэффициент
     * @param kd Дифференциальный коэффициент
     * @param t0 Шаг квантования
     * @param min_val Минимальное ограничение выхода
     * @param max_val Максимальное ограничение выхода
     */
    PIDController(double kp, double ki, double kd, double t0, double min_val = 0.0, double max_val = 100.0);

    /**
     * @brief Сброс состояния регулятора в начальное положение.
     */
    void reset();

    /**
     * @brief Расчет нового управляющего воздействия.
     * @param setpoint Заданное значение (уставка, желаемая температура)
     * @param current_value Текущее значение (выход объекта управления)
     * @return Новое значение управляющего сигнала u[k]
     */
    double calculate(double setpoint, double current_value);
};