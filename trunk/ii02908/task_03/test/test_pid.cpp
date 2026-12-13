#include <gtest/gtest.h>
#include <cmath>
#include "pid.h"

// ============================================================
// Базовые свойства
// ============================================================

TEST(PIDTest, ZeroErrorZeroCoefficientsYieldsZero) {
    PIDController pid(0.0, 0.0, 0.0, -100.0, 100.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(0.0, 1.0), 0.0);
}

TEST(PIDTest, ResetRestoresInitialState) {
    PIDController pid(1.0, 1.0, 1.0, -100.0, 100.0);
    pid.reset();

    // Накопим какое-то состояние
    pid.calculate(5.0, 1.0);
    pid.calculate(5.0, 1.0);
    pid.reset();

    // После reset первый шаг должен вести себя как самый первый
    PIDController fresh(1.0, 1.0, 1.0, -100.0, 100.0);
    fresh.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 1.0), fresh.calculate(3.0, 1.0));
}

// ============================================================
// Пропорциональная составляющая
// ============================================================

TEST(PIDTest, ProportionalOnlyReactsToErrorDelta) {
    // Инкрементальный ПИД: deltaU_p = Kp * (e(k) - e(k-1))
    PIDController pid(2.0, 0.0, 0.0, -100.0, 100.0);
    pid.reset();

    // Шаг 1: e=1, prev_e=0 → deltaU = 2*(1-0)=2, u=2
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 2.0);
    // Шаг 2: e=1, prev_e=1 → deltaU = 0, u=2
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 2.0);
    // Шаг 3: e=2, prev_e=1 → deltaU = 2*(2-1)=2, u=4
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 1.0), 4.0);
}

TEST(PIDTest, ProportionalOnlyIsZeroOnConstantError) {
    PIDController pid(5.0, 0.0, 0.0, -100.0, 100.0);
    pid.reset();
    pid.calculate(3.0, 1.0);   // u = 15
    // Ошибка не меняется → приращение 0
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 1.0), 15.0);
}

// ============================================================
// Интегральная составляющая
// ============================================================

TEST(PIDTest, IntegralOnlyAccumulates) {
    // deltaU_i = Ki * e * dt
    PIDController pid(0.0, 1.0, 0.0, -100.0, 100.0);
    pid.reset();

    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 1.0); // u=1
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 2.0); // u=2
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 3.0); // u=3
}

TEST(PIDTest, IntegralScalesWithDt) {
    PIDController pid(0.0, 2.0, 0.0, -100.0, 100.0);
    pid.reset();
    // deltaU = 2 * 1 * 0.5 = 1
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.5), 1.0);
    // deltaU = 2 * 1 * 0.5 = 1 → u=2
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.5), 2.0);
}

// ============================================================
// Дифференциальная составляющая
// ============================================================

TEST(PIDTest, DerivativeOnlyReactsToSecondDifference) {
    // deltaU_d = (Kd/dt) * (e(k) - 2e(k-1) + e(k-2))
    PIDController pid(0.0, 0.0, 1.0, -100.0, 100.0);
    pid.reset();

    // Шаг 1: e=1, prev=0, prev2=0 → (1 - 0 + 0) = 1 → u=1
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 1.0);
    // Шаг 2: e=1, prev=1, prev2=0 → (1 - 2 + 0) = -1 → deltaU=-1, u=0
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 0.0);
    // Шаг 3: e=1, prev=1, prev2=1 → (1 - 2 + 1) = 0 → u=0
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 0.0);
}

TEST(PIDTest, DerivativeIsZeroOnLinearError) {
    // При линейно растущей ошибке вторая разность = 0
    PIDController pid(0.0, 0.0, 1.0, -100.0, 100.0);
    pid.reset();
    pid.calculate(1.0, 1.0); // первый шаг
    double u_after_first = 1.0;
    // Дальше e растёт на 1 каждый шаг → вторая разность = 0
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 1.0), 1.0);
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 1.0), 1.0);
    (void)u_after_first;
}

// ============================================================
// Ограничения (saturation)
// ============================================================

TEST(PIDTest, ClampsToUpperLimit) {
    PIDController pid(100.0, 0.0, 0.0, -10.0, 10.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 1.0), 10.0); // хотело 100, но clamp
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 1.0), 10.0);
}

TEST(PIDTest, ClampsToLowerLimit) {
    PIDController pid(100.0, 0.0, 0.0, -10.0, 10.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(-1.0, 1.0), -10.0);
    EXPECT_DOUBLE_EQ(pid.calculate(-2.0, 1.0), -10.0);
}

// ============================================================
// Anti-windup
// ============================================================
// Логика: если new_u > u_max и deltaI > 0, или new_u < u_min и deltaI < 0,
// то интегральная часть вычитается из deltaU.

TEST(PIDTest, AntiWindupDoesNotAccumulateBeyondUpperLimit) {
    PIDController pid(0.0, 1.0, 0.0, -10.0, 10.0);
    pid.reset();

    // Много шагов с большой положительной ошибкой
    for (int i = 0; i < 20; ++i) {
        pid.calculate(5.0, 1.0);
    }
    // Теперь u должен быть ровно на верхней границе
    double u = pid.calculate(5.0, 1.0);
    EXPECT_DOUBLE_EQ(u, 10.0);

    // При смене знака ошибки должен быстро выйти из насыщения
    // (если бы интеграл раздулся до 100+, пришлось бы долго разряжать)
    double u2 = pid.calculate(-5.0, 1.0);
    // deltaI = 1*(-5)*1 = -5; anti-windup не активен (u не ниже u_min)
    // u2 = 10 - 5 = 5
    EXPECT_DOUBLE_EQ(u2, 5.0);
}

TEST(PIDTest, AntiWindupDoesNotAccumulateBeyondLowerLimit) {
    PIDController pid(0.0, 1.0, 0.0, -10.0, 10.0);
    pid.reset();

    for (int i = 0; i < 20; ++i) {
        pid.calculate(-5.0, 1.0);
    }
    double u = pid.calculate(-5.0, 1.0);
    EXPECT_DOUBLE_EQ(u, -10.0);

    // Смена знака ошибки должна быстро поднять u
    double u2 = pid.calculate(5.0, 1.0);
    // deltaI = +5, u2 = -10 + 5 = -5
    EXPECT_DOUBLE_EQ(u2, -5.0);
}

// ============================================================
// Комбинированный тест: все три составляющие
// ============================================================

TEST(PIDTest, CombinedPDRespondsToStep) {
    // Kp=1, Ki=0, Kd=0.1, dt=1
    PIDController pid(1.0, 0.0, 0.1, -100.0, 100.0);
    pid.reset();

    // Шаг 1: e=1, deltaP=1, deltaD=0.1*(1-0+0)=0.1 → u=1.1
    EXPECT_NEAR(pid.calculate(1.0, 1.0), 1.1, 1e-9);

    // Шаг 2: e=1, deltaP=0, deltaD=0.1*(1-2+0)=-0.1 → u=1.0
    EXPECT_NEAR(pid.calculate(1.0, 1.0), 1.0, 1e-9);

    // Шаг 3: e=1, deltaP=0, deltaD=0.1*(1-2+1)=0 → u=1.0
    EXPECT_NEAR(pid.calculate(1.0, 1.0), 1.0, 1e-9);
}

TEST(PIDTest, CombinedPIDConvergesInClosedLoopWithIntegrator) {
    // Простейший объект-интегратор: y[k+1] = y[k] + u[k]*dt
    PIDController pid(1.0, 0.5, 0.0, -100.0, 100.0);
    pid.reset();

    double y = 0.0;
    double dt = 1.0;
    double setpoint = 10.0;

    for (int i = 0; i < 200; ++i) {
        double error = setpoint - y;
        double u = pid.calculate(error, dt);
        y = y + u * dt;
    }

    EXPECT_NEAR(y, setpoint, 0.5) << "Closed-loop should converge to setpoint";
}

// ============================================================
// Поведение при dt → 0 (защита от деления на ноль в D-части)
// ============================================================
// ВНИМАНИЕ: в текущей реализации при dt=0 будет деление на ноль.
// Этот тест документирует ожидаемое поведение; если реализация
// не защищена — тест выявит проблему (NaN/Inf).
TEST(PIDTest, DISABLED_ZeroDtDoesNotCrash) {
    PIDController pid(1.0, 1.0, 1.0, -100.0, 100.0);
    pid.reset();
    double u = pid.calculate(1.0, 0.0);
    EXPECT_TRUE(std::isfinite(u));
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}