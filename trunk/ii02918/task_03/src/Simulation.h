#pragma once
#include <memory>
#include <vector>
#include <string>
#include "DynamicModel.h"
#include "PIDController.h"

struct SimulationStep {
    int tau;
    double setpoint;
    double output;
    double error;
    double control;
};

class Simulation {
private:
    std::unique_ptr<ControlModel> plant;
    PIDController pid;

public:
    Simulation(std::unique_ptr<ControlModel> p, double kp, double ki, double kd, double t0);
    std::vector<SimulationStep> runFixed(int n, double setpoint);
    std::vector<SimulationStep> runUntilSteady(double epsilon, double setpoint, int max_steps = 1000);
};