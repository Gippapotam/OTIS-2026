#pragma once
#include "DynamicModel.h"
#include <sstream>
#include <algorithm>

class SatPlant : public ControlModel {
private:
    double p1, p2, minLimit, maxLimit;
    double state = 0.0;

public:
    SatPlant(double a, double b, double lo, double hi)
        : p1(a), p2(b), minLimit(lo), maxLimit(hi) {}

    double saturate(double val) const {
        return std::clamp(val, minLimit, maxLimit);
    }

    double calculate(double input) override {
        state = p1 * state + p2 * saturate(input);
        return state;
    }

    void reset() override { state = 0.0; }

    std::string getInfo() const override {
        std::ostringstream out;
        out << "Saturation Plant (Umin=" << minLimit << ", Umax=" << maxLimit << ")";
        return out.str();
    }
};