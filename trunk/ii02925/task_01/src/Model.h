#pragma once

#include <string>
#include <utility>

class Model {
private:
    std::string modelName;

public:
    explicit Model(std::string name) : modelName(std::move(name)) {}
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
    Model(Model&&) = delete;
    Model& operator=(Model&&) = delete;
    virtual ~Model() = default;

    virtual double step(double u) = 0;
    virtual void reset() = 0;

    const std::string& getName() const {
        return modelName;
    }
};