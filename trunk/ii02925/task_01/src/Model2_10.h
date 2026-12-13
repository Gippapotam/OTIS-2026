#pragma once

#include "Model.h"
#include <cmath>

class Model2_10 final : public Model {
private:
    double a;
    double b;
    double yInit;
    double yCurr;

public:
    Model2_10(double aVal, double bVal, double y0 = 0.0)
        : Model("Model 2.10"),
          a(aVal),
          b(bVal),
          yInit(y0),
          yCurr(y0) {}

    double step(double u) override {
        double yNext = a * std::tanh(yCurr) + b * u * u * u;
        yCurr = yNext;
        return yNext;
    }

    void reset() override {
        yCurr = yInit;
    }
};