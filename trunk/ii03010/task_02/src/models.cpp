#include "models.hpp"

#include <cmath>
#include <ostream>
#include <stdexcept>

namespace otis {

InputSignal makeSignal(SignalKind kind, double amplitude) {
    switch (kind) {
    case SignalKind::constant:
        return [amplitude](std::size_t) { return amplitude; };
    case SignalKind::impulse:
        return [](std::size_t step) { return step == 0 ? 1.0 : 0.0; };
    case SignalKind::harmonic:
        return [](std::size_t step) { return std::sin(static_cast<double>(step)); };
    }
    throw std::invalid_argument("Unknown input signal.");
}

DelayedInputModel::DelayedInputModel(double a, double b, std::size_t delay)
    : a_(a), b_(b), delay_(delay) {
    if (delay_ == 0) {
        throw std::invalid_argument("Input delay k must be positive.");
    }
}

double DelayedInputModel::nextValue(double y, const std::vector<double>& inputs) const {
    // inputs ends at u[tau]. Samples at negative indices are zero.
    const double delayedInput = inputs.size() > delay_
        ? inputs[inputs.size() - 1 - delay_]
        : 0.0;
    return a_ * y + b_ * delayedInput;
}

RelayModel::RelayModel(double a, double b, double epsilon)
    : a_(a), b_(b), epsilon_(epsilon) {
    if (!(epsilon_ >= 0.0)) {
        throw std::invalid_argument("Relay threshold must be nonnegative.");
    }
}

double RelayModel::nextValue(double y, const std::vector<double>& inputs) const {
    const double u = inputs.back();
    const bool relayIsPositive = u > epsilon_ || (u >= -epsilon_ && y > 0.0);
    return a_ * y + (relayIsPositive ? b_ : -b_);
}

DifferentialModel::DifferentialModel(double b, double timeStep)
    : b_(b), timeStep_(timeStep) {
    if (!(timeStep_ > 0.0)) {
        throw std::invalid_argument("Euler time step must be positive.");
    }
}

double DifferentialModel::nextValue(double y, const std::vector<double>& inputs) const {
    return y + timeStep_ * b_ * std::sin(inputs.back());
}

StabilityResult analyzeStability(double a) {
    if (!std::isfinite(a)) {
        throw std::invalid_argument("The characteristic root must be finite.");
    }
    const double magnitude = std::abs(a);
    if (magnitude < 1.0) {
        return {a, Stability::stable};
    }
    if (magnitude == 1.0) {
        return {a, Stability::boundary};
    }
    return {a, Stability::unstable};
}

void printStability(std::ostream& output, const StabilityResult& result) {
    output << "Characteristic equation: z - a = 0. Root z = " << result.root
           << ", |z| = " << std::abs(result.root) << '\n';
    switch (result.status) {
    case Stability::stable:
        output << "Asymptotically stable: |z| < 1.\n";
        break;
    case Stability::boundary:
        output << "Warning: stability boundary (|z| = 1). The free response does not decay.\n";
        break;
    case Stability::unstable:
        output << "Warning: unstable model (|z| > 1). The response can diverge.\n";
        break;
    }
}

} // namespace otis
