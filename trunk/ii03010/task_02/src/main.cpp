#include "models.hpp"
#include "plot.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

namespace {

struct SimulationOptions {
    double initial;
    std::size_t steps;
    const char* plotName;
};

class InputEnded final : public std::runtime_error {
public:
    InputEnded() : std::runtime_error("Input ended before all parameters were entered.") {}
};

class SvgSaveError final : public std::runtime_error {
public:
    SvgSaveError() : std::runtime_error("Could not save the SVG plot.") {}
};

template <typename T, typename Predicate>
T readValue(const char* prompt, Predicate valid) {
    std::string line;
    for (;;) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            throw InputEnded{};
        }
        std::istringstream input(line);
        if (T value{}; input >> value && (input >> std::ws).eof() && valid(value)) {
            return value;
        }
        std::cout << "Invalid value. Check the requested range and use a dot for decimals.\n";
    }
}

double readNumber(const char* prompt) {
    return readValue<double>(prompt, [](double value) { return std::isfinite(value); });
}

template <typename Signal>
void showResponse(const otis::Model& model, const Signal& signal, const SimulationOptions& options,
                  std::optional<double> equilibrium = std::nullopt) {
    const auto rows = otis::simulate(model, signal, options.initial, options.steps);
    std::cout << "\nSimulation results\n"
              << std::setw(8) << "Step" << std::setw(17) << "Input u"
              << std::setw(17) << "Before y" << std::setw(17) << "After y" << '\n'
              << std::fixed << std::setprecision(6);
    for (const auto& row : rows) {
        std::cout << std::setw(8) << row.step << std::setw(17) << row.input
                  << std::setw(17) << row.before << std::setw(17) << row.after << '\n';
    }
    if (equilibrium.has_value()) {
        std::cout << "Predicted equilibrium y = " << *equilibrium << '\n'
                  << "Absolute error at the last step = " << std::scientific
                  << std::abs(rows.back().after - *equilibrium) << '\n';
    }

    const auto plotDirectory = std::filesystem::path(OTIS_PLOT_DIR).lexically_normal();
    std::filesystem::create_directories(plotDirectory);
    const auto path = plotDirectory / options.plotName;
    std::ofstream svg(path);
    otis::writeSvg(svg, rows, equilibrium);
    svg.close();
    if (!svg) {
        throw SvgSaveError{};
    }
    std::cout << "SVG plot saved to " << path.string() << '\n';

#ifdef _WIN32
    const auto result = reinterpret_cast<INT_PTR>(
        ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
    if (result <= 32) {
        std::cerr << "Warning: Could not open the saved SVG plot (Windows shell code "
                  << result << "). Open it manually using the path above.\n";
    }
#endif
}

void runDelayed(double a, double b, std::size_t delay, otis::SignalKind kind, double amplitude,
                const SimulationOptions& options) {
    const auto result = otis::analyzeStability(a);
    otis::printStability(std::cout, result);

    std::optional<double> equilibrium;
    if (kind == otis::SignalKind::constant && result.status == otis::Stability::stable) {
        const double limit = b * amplitude / (1.0 - a);
        if (std::isfinite(limit)) {
            equilibrium = limit;
        }
    }
    const otis::DelayedInputModel model(a, b, delay);
    showResponse(model, otis::makeSignal(kind, amplitude), options, equilibrium);
}

void runDemo() {
    constexpr double a = 0.5;
    constexpr double b = 2.0;
    constexpr std::size_t delay = 2;
    constexpr double amplitude = 1.0;
    constexpr double initial = 0.0;
    constexpr std::size_t steps = 20;

    std::cout << "Model 1.2 with constant input: a = " << a << ", b = " << b
              << ", k = " << delay << ", u = " << amplitude
              << ", y[0] = " << initial << ", n = " << steps << '\n';
    runDelayed(a, b, delay, otis::SignalKind::constant, amplitude, {initial, steps, "demo.svg"});
}

void runInteractive() {
    std::cout << "1 - Model 1.2 (delayed input)\n"
              << "2 - Model 2.7 (relay with hysteresis)\n"
              << "3 - Model 3.5 (differential equation)\n";
    const auto isMenuChoice = [](int number) { return number >= 1 && number <= 3; };
    const int choice = readValue<int>("Choose a model (1-3): ", isMenuChoice);

    std::cout << "\n1 - Constant input\n2 - Unit impulse\n3 - Harmonic input sin(tau)\n";
    const auto kind = static_cast<otis::SignalKind>(
        readValue<int>("Choose a signal (1-3): ", isMenuChoice));
    const double amplitude = kind == otis::SignalKind::constant
        ? readNumber("Constant input value: ")
        : 1.0;
    const auto isPositive = [](int number) { return number > 0; };
    const auto steps = static_cast<std::size_t>(
        readValue<int>("Number of steps n: ", isPositive));
    const double initial = readNumber("Initial output y[0]: ");

    if (choice == 1) {
        const double a = readNumber("Coefficient a: ");
        const double b = readNumber("Coefficient b: ");
        const auto delay = static_cast<std::size_t>(
            readValue<int>("Input delay k: ", isPositive));
        runDelayed(a, b, delay, kind, amplitude, {initial, steps, "simulation.svg"});
    } else if (choice == 2) {
        const double a = readNumber("Coefficient a: ");
        const double b = readNumber("Coefficient b: ");
        const double epsilon = readValue<double>("Relay threshold epsilon: ", [](double value) {
            return std::isfinite(value) && value >= 0.0;
        });
        const otis::RelayModel model(a, b, epsilon);
        showResponse(model, otis::makeSignal(kind, amplitude), {initial, steps, "simulation.svg"});
    } else {
        const double b = readNumber("Coefficient b: ");
        const double dt = readValue<double>("Euler time step dt: ", [](double value) {
            return std::isfinite(value) && value > 0.0;
        });
        const otis::DifferentialModel model(b, dt);
        showResponse(model, otis::makeSignal(kind, amplitude), {initial, steps, "simulation.svg"});
    }
}

} // namespace

int main(int argc, char* argv[]) {
    std::cout << "OTIS Laboratory 2 | ii03010 | Variant 21\n\n";
    try {
        if (argc == 1) {
            runInteractive();
        } else if (argc == 2 && std::string(argv[1]) == "--demo") {
            runDemo();
        } else {
            std::cerr << "Usage: ii03010_task_02 [--demo]\n";
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
