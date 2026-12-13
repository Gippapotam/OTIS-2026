#pragma once

#include "Model.h"

class Model1_8 final : public Model {
private:
    double a1;
    double a2;
    double b1;
    double b2;
    double yInit;
    double yCurr;
    double yPrev;
    double uPrev = 0.0;

public:
    Model1_8(double a1Val, double a2Val, double b1Val, double b2Val, double y0 = 0.0)
        : Model("Model 1.8"),
          a1(a1Val),
          a2(a2Val),
          b1(b1Val),
          b2(b2Val),
          yInit(y0),
          yCurr(y0),
          yPrev(y0) {}

    double step(double u) override {
        double yNext = a1 * yCurr + a2 * yPrev + b1 * u + b2 * uPrev;
        yPrev = yCurr;
        yCurr = yNext;
        uPrev = u;
        return yNext;
    }

    void reset() override {
        yCurr = yInit;
        yPrev = yInit;
        uPrev = 0.0;
    }
};