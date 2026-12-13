/** @file
 *  @brief Математические модели варианта 25 из лабораторной работы № 1.
 */
#pragma once
#include <cmath>
#include <stdexcept>

/// Общий интерфейс объекта управления. Перед первым шагом температура равна y0.
class Model {
private:
    double initialY; ///< Исходная температура.
    double y;        ///< Последнее рассчитанное значение.
protected:
    /// Сохраняет температуру, рассчитанную конкретной моделью.
    void setValue(double nextY) { y = nextY; }

public:
    /// Создаёт объект с начальной температурой y0.
    explicit Model(double y0) : initialY(y0), y(y0) {}
    virtual ~Model() = default;
    /// Вычисляет y(k+1) по текущему сигналу u(k) и изменяет состояние.
    virtual double next(double u) = 0;
    /// Возвращает множитель начального отклонения при одинаковых входах.
    virtual double pole() const = 0;
    /// Восстанавливает начальную температуру перед новым опытом.
    virtual void reset() { y = initialY; }
    /// Возвращает y(k) до следующего воздействия.
    double value() const { return y; }
};

/// Линейная модель 1.10. Второй канал получает управление с задержкой на два шага.
class Model1_10 : public Model {
    double a1;
    double b1;
    double b2;
    double previous = 0;
    double delayed = 0;
public:
    /// Задаёт коэффициенты температуры, текущего входа и входа с задержкой.
    Model1_10(double a1, double b1, double b2, double y0 = 0)
        : Model(y0), a1(a1), b1(b1), b2(b2) {}

    /// При вычислении y(3) впервые используется задержанный сигнал u(0).
    double next(double u) override {
        setValue(a1 * value() + b1 * u + b2 * delayed);
        delayed = previous;
        previous = u;
        return value();
    }
    /// Обнуляет оба предшествующих управления и восстанавливает y0.
    void reset() override {
        Model::reset();
        previous = 0;
        delayed = 0;
    }
    /// Характеристический корень объекта равен a1.
    double pole() const override { return a1; }
};

/// Нелинейная модель 2.5. Преобразование входа ограничено по модулю единицей.
class Model2_5 : public Model {
    double a;
    double b;
public:
    /// Задаёт коэффициенты a, b и начальную температуру.
    Model2_5(double a, double b, double y0 = 0) : Model(y0), a(a), b(b) {}
    /// Функция expm1 сохраняет точность при малом модуле управления.
    double next(double u) override {
        double magnitude = -std::expm1(-std::abs(u));
        setValue(a * value() + b * std::copysign(magnitude, u));
        return value();
    }
    /// При одинаковых управлениях разность состояний умножается на a.
    double pole() const override { return a; }
};

/// Модель 3.10. Уравнение с постоянным смещением решается методом Эйлера.
class Model3_10 : public Model {
    double a;
    double b;
    double dt;
public:
    /// Задаёт коэффициенты, положительный шаг интегрирования и начальную температуру.
    Model3_10(double a, double b, double dt, double y0 = 0)
        : Model(y0), a(a), b(b), dt(dt) {
        if (!std::isfinite(dt) || dt <= 0)
            throw std::invalid_argument("Шаг Эйлера должен быть положительным");
    }
    /// Выполняет один шаг для производной dy/dt = -a*y + b + u.
    double next(double u) override {
        const double current = value();
        setValue(current + dt * (-a * current + b + u));
        return value();
    }
    /// Возвращает множитель схемы Эйлера, равный 1 - a*dt.
    double pole() const override { return 1 - a * dt; }
};
