#include <gtest/gtest.h>
#include "PIDController.h"

// Тест 1: Проверка расчетов ПИД-регулятора без ограничений
TEST(PIDControllerTest, BasicCalculation) {
    // Kp = 2, Ki = 0.5, Kd = 0.1, T0 = 0.1
    PIDController pid(2.0, 0.5, 0.1, 0.1, -100.0, 100.0);
    
    // Шаг 1: setpoint=10, current=0. Ошибка = 10.
    // dU = 2*(10-0) + 0.5*10*0.1 + (0.1/0.1)*(10 - 2*0 + 0) = 20 + 0.5 + 10 = 30.5
    // u = 0 + 30.5 = 30.5
    double u1 = pid.calculate(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u1, 30.5);
}

// Тест 2: Проверка ограничения (Anti-windup)
TEST(PIDControllerTest, AntiWindupLimit) {
    // Ограничим выход в диапазоне [0, 50]
    PIDController pid(10.0, 0.0, 0.0, 0.1, 0.0, 50.0);
    
    // Ошибка большая, ПИД захочет выдать 100, но должен обрезать до 50
    double u = pid.calculate(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 50.0);
}

// Тест 3: Проверка сброса (reset)
TEST(PIDControllerTest, ResetState) {
    PIDController pid(2.0, 0.5, 0.1, 0.1, -100.0, 100.0);
    pid.calculate(10.0, 0.0); // Делаем шаг
    pid.reset();              // Сбрасываем
    
    // После сброса ошибка снова считается с нуля
    double u = pid.calculate(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 30.5); 
}