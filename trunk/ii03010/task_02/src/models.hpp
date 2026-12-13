#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <stdexcept>
#include <vector>

namespace otis {

using InputSignal = std::function<double(std::size_t)>;

enum class SignalKind { constant = 1, impulse, harmonic };
InputSignal makeSignal(SignalKind kind, double amplitude = 1.0);

class Model {
public:
    virtual ~Model() = default;
    virtual double nextValue(double y, const std::vector<double>& inputs) const = 0;
};

class DelayedInputModel final : public Model {
public:
    DelayedInputModel(double a, double b, std::size_t delay);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double a_;
    double b_;
    std::size_t delay_;
};

class RelayModel final : public Model {
public:
    RelayModel(double a, double b, double epsilon);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double a_;
    double b_;
    double epsilon_;
};

class DifferentialModel final : public Model {
public:
    DifferentialModel(double b, double timeStep);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double b_;
    double timeStep_;
};

struct SimulationRow {
    std::size_t step;
    double input;
    double before;
    double after;
};

template <typename Signal>
std::vector<SimulationRow> simulate(
    const Model& model, const Signal& signal, double initial, std::size_t steps) {
    if (steps == 0 || !std::isfinite(initial)) {
        throw std::invalid_argument("Simulation requires positive steps and a finite initial state.");
    }

    std::vector<SimulationRow> rows;
    std::vector<double> inputs;
    rows.reserve(steps);
    inputs.reserve(steps);

    double y = initial;
    for (std::size_t tau = 0; tau < steps; ++tau) {
        const double u = signal(tau);
        if (!std::isfinite(u)) {
            throw std::domain_error("Input signal produced a non-finite value.");
        }
        inputs.push_back(u);

        const double next = model.nextValue(y, inputs);
        if (!std::isfinite(next)) {
            throw std::overflow_error("Output is no longer finite. Reduce the parameters or step count.");
        }
        rows.push_back({tau + 1, u, y, next});
        y = next;
    }
    return rows;
}

enum class Stability { stable, boundary, unstable };

struct StabilityResult {
    double root;
    Stability status;
};

StabilityResult analyzeStability(double a);
void printStability(std::ostream& output, const StabilityResult& result);

} // namespace otis
