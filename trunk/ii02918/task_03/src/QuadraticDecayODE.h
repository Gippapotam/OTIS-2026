#pragma once
#include "DynamicModel.h"
#include "StabilityAnalyzer.h"
#include <cmath>
#include <sstream>

class QuadraticPlant : public ControlModel {
private:
    double p1, p2, gain, dt;
    double state = 1.0;

public:
    QuadraticPlant(double a1, double a2, double b, double step)
        : p1(a1), p2(a2), gain(b), dt(step) {}

    double calculate(double input) override {
        double deriv = -p1 * state - p2 * state * state + gain * input;
        state = state + dt * deriv;
        return state;
    }

    void reset() override { state = 1.0; }

    std::string getInfo() const override {
        std::ostringstream out;
        out << "Quadratic Plant (dt=" << dt << ")";
        return out.str();
    }

    bool checkStability() const override {
    return StabilityCheck::isEulerStable(p1, p2, dt, 1.0);
}
};