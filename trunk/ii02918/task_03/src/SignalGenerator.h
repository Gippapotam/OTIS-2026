#pragma once
#include <cmath>
#include <string>

class ControlSignal {
public:
    virtual ~ControlSignal() = default;
    virtual double getValue(int step) const = 0;
    virtual std::string getName() const = 0;
};

class StepControl : public ControlSignal {
    double amplitude;
public:
    explicit StepControl(double a = 1.0) : amplitude(a) {}
    double getValue(int) const override { return amplitude; }
    std::string getName() const override { return "Step"; }
};

class BurstControl : public ControlSignal {
public:
    double getValue(int step) const override { return (step == 1) ? 1.0 : 0.0; }
    std::string getName() const override { return "Burst"; }
};

class HarmonicControl : public ControlSignal {
public:
    double getValue(int step) const override { return std::sin(static_cast<double>(step)); }
    std::string getName() const override { return "Harmonic"; }
};