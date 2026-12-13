#pragma once
#include <string>


class ControlModel {
public:
    virtual ~ControlModel() = default;

    virtual double calculate(double input) = 0;
    virtual void reset() = 0;
    virtual std::string getInfo() const = 0;

    virtual bool checkStability() const { return true; }
    virtual std::string getWarning() const { return ""; }
};