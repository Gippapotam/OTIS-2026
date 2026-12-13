#include "PIDController.h"
#include <algorithm> // Для std::clamp

PIDController::PIDController(double kp, double ki, double kd, double t0, double min_val, double max_val)
    : Kp(kp), Ki(ki), Kd(kd), T0(t0), u_prev(0.0), e_prev(0.0), e_prev2(0.0), u_min(min_val), u_max(max_val) {
}

void PIDController::reset() {
    u_prev = 0.0;
    e_prev = 0.0;
    e_prev2 = 0.0;
}

double PIDController::calculate(double setpoint, double current_value) {
    // 1. Вычисляем текущую ошибку
    double e = setpoint - current_value;

    // 2. Вычисляем приращение управляющего воздействия (инкрементная форма)
    // Формула из методички: dU = Kp*(e - e_prev) + Ki*e*T0 + (Kd/T0)*(e - 2*e_prev + e_prev2)
    double dU = Kp * (e - e_prev) + Ki * e * T0 + (Kd / T0) * (e - 2.0 * e_prev + e_prev2);

    // 3. Новое управляющее воздействие
    double u = u_prev + dU;

    // 4. Anti-windup: ограничиваем u физическими пределами актуатора
    u = std::clamp(u, u_min, u_max);

    // 5. Обновляем состояние для следующего шага
    u_prev = u;
    e_prev2 = e_prev;
    e_prev = e;

    return u;
}