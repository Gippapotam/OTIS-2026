#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

#include "Model.h"
#include "Model1_8.h"
#include "Model2_10.h"
#include "Model3_2.h"

namespace {

void waitForExit() {
    std::cout << "\nPress Enter to exit...";
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

double getSignal(int signalType, int step, double stepAmplitude) {
    if (signalType == 1) {
        return stepAmplitude;
    }
    if (signalType == 2) {
        return (step == 0) ? 1.0 : 0.0;
    }
    return std::sin(static_cast<double>(step));
}

std::string getSignalName(int signalType) {
    if (signalType == 1) {
        return "Step";
    }
    if (signalType == 2) {
        return "Impulse";
    }
    return "Harmonic";
}

} // namespace

int main() {
    std::cout << "Select model:\n"
              << "1 - Model 1.8 (Linear)\n"
              << "2 - Model 2.10 (Non-linear Hyperbolic Tangent)\n"
              << "3 - Model 3.2 (Differential Equation)\n"
              << "Choice (1-3): ";

    int modelChoice = 0;
    if (!(std::cin >> modelChoice) || modelChoice < 1 || modelChoice > 3) {
        std::cerr << "Error: Invalid model choice. Please enter 1, 2, or 3.\n";
        waitForExit();
        return 1;
    }

    double y0 = 0.0;
    std::cout << "\nEnter initial value y0: ";
    if (!(std::cin >> y0)) {
        std::cerr << "Error: Invalid initial value.\n";
        waitForExit();
        return 1;
    }

    std::unique_ptr<Model> model;

    if (modelChoice == 1) {
        double a1 = 0.0;
        double a2 = 0.0;
        double b1 = 0.0;
        double b2 = 0.0;
        std::cout << "Enter a1, a2, b1, b2 (separated by space): ";
        if (!(std::cin >> a1 >> a2 >> b1 >> b2)) {
            std::cerr << "Error: Invalid coefficients for Model 1.8.\n";
            waitForExit();
            return 1;
        }
        model = std::make_unique<Model1_8>(a1, a2, b1, b2, y0);
    } else if (modelChoice == 2) {
        double a = 0.0;
        double b = 0.0;
        std::cout << "Enter a, b (separated by space): ";
        if (!(std::cin >> a >> b)) {
            std::cerr << "Error: Invalid coefficients for Model 2.10.\n";
            waitForExit();
            return 1;
        }
        model = std::make_unique<Model2_10>(a, b, y0);
    } else {
        double b = 0.0;
        double dt = 0.1;
        std::cout << "Enter b, dt (separated by space): ";
        if (!(std::cin >> b >> dt) || dt <= 0.0) {
            std::cerr << "Error: Invalid parameters for Model 3.2 (dt must be > 0).\n";
            waitForExit();
            return 1;
        }
        model = std::make_unique<Model3_2>(b, dt, y0);
    }

    std::cout << "\nSelect input signal u(t):\n"
              << "1 - Step (u = const)\n"
              << "2 - Impulse (u(0) = 1, u(t>0) = 0)\n"
              << "3 - Harmonic (u(t) = sin(t))\n"
              << "Choice (1-3): ";

    int signalChoice = 0;
    if (!(std::cin >> signalChoice) || signalChoice < 1 || signalChoice > 3) {
        std::cerr << "Error: Invalid signal choice. Please enter 1, 2, or 3.\n";
        waitForExit();
        return 1;
    }

    double stepAmp = 1.0;
    if (signalChoice == 1) {
        std::cout << "Enter step amplitude u_const: ";
        if (!(std::cin >> stepAmp)) {
            std::cerr << "Error: Invalid amplitude value.\n";
            waitForExit();
            return 1;
        }
    }

    int steps = 0;
    std::cout << "\nEnter number of simulation steps n: ";
    if (!(std::cin >> steps) || steps <= 0) {
        std::cerr << "Error: Number of steps must be greater than 0.\n";
        waitForExit();
        return 1;
    }

    std::ofstream csv("results.csv");
    if (!csv.is_open()) {
        std::cerr << "Error: Could not open results.csv for writing.\n";
        waitForExit();
        return 1;
    }

    std::string signalName = getSignalName(signalChoice);
    csv << "step,u,y,model,signal\n";

    std::cout << "\n--- Simulation: " << model->getName()
              << " | Signal: " << signalName << " ---\n\n";
    std::cout << std::setw(8) << "Step"
              << std::setw(15) << "u(t)"
              << std::setw(15) << "y(t+1)\n\n";

    std::cout << std::fixed << std::setprecision(4);

    for (int t = 0; t < steps; ++t) {
        double u = getSignal(signalChoice, t, stepAmp);
        double y = model->step(u);

        std::cout << std::setw(8) << t
                  << std::setw(15) << u
                  << std::setw(15) << y << "\n";

        csv << t << "," << u << "," << y << ","
            << model->getName() << "," << signalName << "\n";
    }
    csv.close();

    std::cout << "\nData saved to results.csv. Launching plot.py...\n";
    std::system("python plot.py");
    return 0;
}