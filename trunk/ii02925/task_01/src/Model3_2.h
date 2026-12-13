#pragma once

#include "Model.h"

class Model3_2 final : public Model {
private:
    double b;
    double dt;
    double yInit;
    double yCurr;

public:
    Model3_2(double bVal, double dtVal, double y0 = 0.0)
        : Model("Model 3.2"),
          b(bVal),
          dt(dtVal),
          yInit(y0),
          yCurr(y0) {}

    double step(double u) override {
        yCurr += dt * b * u;
        return yCurr;
    }

    void reset() override {
        yCurr = yInit;
    }
};