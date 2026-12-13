#include "Simulation.h"
#include <cmath>

Simulation::Simulation(std::unique_ptr<ControlModel> p, double kp, double ki, double kd, double t0)
    : plant(std::move(p)), pid(kp, ki, kd, t0) {}

std::vector<SimulationStep> Simulation::runFixed(int n, double setpoint) {
    std::vector<SimulationStep> results;
    plant->reset();
    pid.reset();

    double current_y = 0.0; // Начальное состояние модели

    for (int tau = 1; tau <= n; ++tau) {
        // 1. ПИД считает управляющее воздействие на основе текущего выхода
        double u = pid.calculate(setpoint, current_y);

        // 2. Подаем u на модель и получаем новое y
        current_y = plant->calculate(u);

        // 3. Сохраняем шаг
        results.push_back({tau, setpoint, current_y, setpoint - current_y, u});
    }
    return results;
}

std::vector<SimulationStep> Simulation::runUntilSteady(double epsilon, double setpoint, int max_steps) {
    std::vector<SimulationStep> results;
    plant->reset();
    pid.reset();

    double current_y = 0.0;

    for (int tau = 1; tau <= max_steps; ++tau) {
        double u = pid.calculate(setpoint, current_y);
        current_y = plant->calculate(u);
        double e = setpoint - current_y;

        results.push_back({tau, setpoint, current_y, e, u});

        if (std::abs(e) < epsilon) {
            break;
        }
    }
    return results;
}