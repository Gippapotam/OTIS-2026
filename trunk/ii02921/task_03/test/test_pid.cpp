#include <gtest/gtest.h>
#include <stdexcept>
#include <cmath>
#include "pid_controller.hpp"

// ============================================================
// ТЕСТ 1. Проверка конструктора и геттеров
// ============================================================
TEST(PIDControllerTest, ConstructorSetsCoefficients)
{
    PIDController pid(2.5, 1.5, 0.5, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.getKp(), 2.5);
    EXPECT_DOUBLE_EQ(pid.getKi(), 1.5);
    EXPECT_DOUBLE_EQ(pid.getKd(), 0.5);
    EXPECT_DOUBLE_EQ(pid.getOutput(), 0.0);
}

// ============================================================
// ТЕСТ 2. Некорректные пределы вызывают исключение
// ============================================================
TEST(PIDControllerTest, InvalidLimitsThrowException)
{
    EXPECT_THROW(
        PIDController(1.0, 0.0, 0.0, 5.0, 5.0),
        std::invalid_argument
    );
    EXPECT_THROW(
        PIDController(1.0, 0.0, 0.0, 10.0, -10.0),
        std::invalid_argument
    );
}

// ============================================================
// ТЕСТ 3. Нулевой или отрицательный шаг времени недопустим
// ============================================================
TEST(PIDControllerTest, ZeroTimeStepThrowsException)
{
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    EXPECT_THROW(pid.calculate(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(pid.calculate(1.0, -0.1), std::invalid_argument);
}

// ============================================================
// ТЕСТ 4. Только пропорциональная составляющая
// ============================================================
TEST(PIDControllerTest, ProportionalOnlyResponse)
{
    PIDController pid(2.0, 0.0, 0.0, -100.0, 100.0);

    // Первый шаг после сброса: пропорциональная часть даёт десятку
    const double output = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(output, 10.0);
}

// ============================================================
// ТЕСТ 5. Только интегральная составляющая
// ============================================================
TEST(PIDControllerTest, IntegralAccumulates)
{
    PIDController pid(0.0, 1.0, 0.0, -100.0, 100.0);

    // Первый шаг: интегратор накапливает половину единицы
    const double first = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(first, 0.5);

    // Второй шаг: накопленная сумма удваивается
    const double second = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(second, 1.0);

    // Третий шаг: накопление продолжается равномерно
    const double third = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(third, 1.5);
}

// ============================================================
// ТЕСТ 6. Только дифференциальная составляющая
// ============================================================
TEST(PIDControllerTest, DerivativeReactsToErrorChange)
{
    PIDController pid(0.0, 0.0, 1.0, -1000.0, 1000.0);

    // Первый шаг: производная реагирует на скачок ошибки
    const double first = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(first, 50.0);

    // Второй шаг: ошибка перестала меняться, производная гасит прошлый выброс
    const double second = pid.calculate(5.0, 0.1);
    EXPECT_DOUBLE_EQ(second, 0.0);
}

// ============================================================
// ТЕСТ 7. Ограничение управляющего сигнала сверху
// ============================================================
TEST(PIDControllerTest, OutputDoesNotExceedMaximum)
{
    PIDController pid(100.0, 0.0, 0.0, -5.0, 5.0);

    // Расчётное значение远超 превышает верхний предел, ожидается насыщение
    const double output = pid.calculate(10.0, 0.1);
    EXPECT_LE(output, 5.0);
    EXPECT_DOUBLE_EQ(output, 5.0);
}

// ============================================================
// ТЕСТ 8. Ограничение управляющего сигнала снизу
// ============================================================
TEST(PIDControllerTest, OutputDoesNotGoBelowMinimum)
{
    PIDController pid(100.0, 0.0, 0.0, -5.0, 5.0);
    const double output = pid.calculate(-10.0, 0.1);
    EXPECT_GE(output, -5.0);
    EXPECT_DOUBLE_EQ(output, -5.0);
}

// ============================================================
// ТЕСТ 9. Анти-виндап не даёт интегратору разгоняться
// ============================================================
TEST(PIDControllerTest, AntiWindupPreventsIntegralGrowth)
{
    PIDController pid(0.0, 10.0, 0.0, -5.0, 5.0);

    // Приращение интегратора выходит за предел, анти-виндап его обнуляет
    const double first = pid.calculate(10.0, 0.1);
    EXPECT_DOUBLE_EQ(first, 0.0);

    // Повторные шаги не должны разгонять интегратор
    const double second = pid.calculate(10.0, 0.1);
    EXPECT_DOUBLE_EQ(second, 0.0);
}

// ============================================================
// ТЕСТ 10. Сброс очищает историю ошибок
// ============================================================
TEST(PIDControllerTest, ResetClearsPreviousErrors)
{
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    pid.calculate(2.0, 0.1);
    pid.calculate(3.0, 0.1);
    pid.reset();

    // После сброса история ошибок пуста, ожидаем тройку
    const double output = pid.calculate(3.0, 0.1);
    EXPECT_DOUBLE_EQ(output, 3.0);
}

// ============================================================
// ТЕСТ 11. Сброс с начальным управляющим воздействием
// ============================================================
TEST(PIDControllerTest, ResetWithInitialOutput)
{
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    pid.reset(5.0);

    // Регулятор стартует с заданным воздействием и удерживает его
    const double output = pid.calculate(0.0, 0.1);
    EXPECT_DOUBLE_EQ(output, 5.0);
}

// ============================================================
// ТЕСТ 12. Сброс ограничивает начальное воздействие диапазоном
// ============================================================
TEST(PIDControllerTest, ResetClampsInitialOutput)
{
    PIDController pid(1.0, 0.0, 0.0, -5.0, 5.0);
    pid.reset(100.0);
    EXPECT_DOUBLE_EQ(pid.getOutput(), 5.0);

    pid.reset(-100.0);
    EXPECT_DOUBLE_EQ(pid.getOutput(), -5.0);
}