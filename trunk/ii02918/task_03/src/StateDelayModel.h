#pragma once
#include "DynamicModel.h"
#include "StabilityAnalyzer.h"
#include <vector>
#include <cmath>
#include <sstream>

class DelayPlant : public ControlModel {
private:
    double coef1, coef2, gain;
    int delay_steps;
    std::vector<double> history;

public:
    DelayPlant(double c1, double c2, double g, int d)
        : coef1(c1), coef2(c2), gain(g), delay_steps(d) {
        reset();
    }

    double calculate(double input) override {
        double y_delayed = history.front();
        double y_current = history.back();
        double next_y = coef1 * y_current + coef2 * y_delayed + gain * input;
        history.erase(history.begin());
        history.push_back(next_y);
        return next_y;
    }

    void reset() override {
        history.assign(delay_steps + 1, 0.0);
    }

    std::string getInfo() const override {
        std::ostringstream out;
        out << "Delay Plant (k=" << delay_steps << ")";
        return out.str();
    }

   bool checkStability() const override {
    return StabilityCheck::isStateDelayStable(coef1, coef2);
}
};