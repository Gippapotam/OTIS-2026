#include "plot.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace otis {

void writeSvg(std::ostream& out, const std::vector<SimulationRow>& rows,
              std::optional<double> equilibrium) {
    if (rows.empty()) {
        throw std::invalid_argument("Cannot plot an empty simulation.");
    }

    // Scale before taking the range so that even large finite states can be plotted.
    double scale = std::max(1.0, std::abs(rows.front().before));
    for (const auto& row : rows) {
        scale = std::max(scale, std::abs(row.after));
    }
    if (equilibrium.has_value()) {
        scale = std::max(scale, std::abs(*equilibrium));
    }

    double low = rows.front().before / scale;
    double high = low;
    for (const auto& row : rows) {
        low = std::min(low, row.after / scale);
        high = std::max(high, row.after / scale);
    }
    if (equilibrium.has_value()) {
        low = std::min(low, *equilibrium / scale);
        high = std::max(high, *equilibrium / scale);
    }

    if (high == low) {
        low = std::max(-1.0, low - 0.2);
        high = std::min(1.0, high + 0.2);
    }
    const double padding = 0.1 * (high - low);
    const double bottomValue = low - padding;
    const double topValue = high + padding;
    constexpr double left = 86.0;
    constexpr double top = 77.0;
    constexpr double width = 638.0;
    constexpr double height = 290.0;
    constexpr double bottom = top + height;
    const auto x = [&](std::size_t step) {
        return left + width * (static_cast<double>(step) / static_cast<double>(rows.size()));
    };
    const auto y = [&](double value) {
        return top + height * (topValue - value / scale) / (topValue - bottomValue);
    };

    out << R"(<svg xmlns="http://www.w3.org/2000/svg" width="760" height="456" viewBox="0 0 760 456" role="img" aria-labelledby="title">)" << '\n'
        << R"(<title id="title">Simulated output by step</title>)" << '\n'
        << R"(<rect width="100%" height="100%" fill="white"/>)" << '\n'
        << R"(<g font-family="Segoe UI, sans-serif" fill="#202b39" font-size="13">)" << '\n'
        << R"(<text x="86" y="34" font-size="22" font-weight="600">Simulated output by step</text>)" << '\n'
        << R"(<path d="M 86 57 H 113" stroke="#1769aa" stroke-width="3"/><text x="121" y="62">Simulated y</text>)" << '\n';
    if (equilibrium.has_value()) {
        out << R"(<path d="M 239 57 H 266" stroke="#a64308" stroke-width="2" stroke-dasharray="6 4"/>)" << '\n'
            << R"(<text x="274" y="62">Equilibrium y = )" << std::setprecision(7)
            << *equilibrium << "</text>\n";
    }

    for (int tick = 0; tick <= 4; ++tick) {
        const double fraction = static_cast<double>(tick) / 4.0;
        const double value = (1.0 - fraction) * high + fraction * low;
        const double gridY = top + height * (topValue - value) / (topValue - bottomValue);
        out << R"(<path d="M )" << left << ' ' << gridY << " H " << left + width
            << R"(" stroke="#dce4ec"/>)" << '\n'
            << R"(<text text-anchor="end" x="76" y=")" << gridY + 4.0
            << R"(">)" << std::setprecision(4) << value * scale << "</text>\n";
    }

    const std::size_t tickCount = std::min<std::size_t>(rows.size(), 5);
    for (std::size_t tick = 0; tick <= tickCount; ++tick) {
        const std::size_t step = rows.size() / tickCount * tick
            + (rows.size() % tickCount) * tick / tickCount;
        out << R"(<path d="M )" << x(step) << ' ' << top << " V " << bottom + 4.0
            << R"(" stroke="#dce4ec"/>)" << '\n'
            << R"(<text text-anchor="middle" x=")" << x(step) << R"(" y="389">)"
            << step << "</text>\n";
    }
    out << R"(<path d="M 86 77 V 367 H 724" fill="none" stroke="#536272"/>)" << '\n'
        << R"(<text x="405" y="422" text-anchor="middle">Step</text>)" << '\n'
        << R"svg(<text x="21" y="222" text-anchor="middle" transform="rotate(-90 21 222)">Output y</text>)svg" << '\n';

    if (equilibrium.has_value()) {
        out << R"(<path d="M )" << left << ' ' << y(*equilibrium) << " H " << left + width
            << R"(" stroke="#a64308" stroke-width="2" stroke-dasharray="6 4"/>)" << '\n';
    }

    out << std::setprecision(7) << R"(<polyline points=")" << x(0) << ',' << y(rows.front().before);
    for (const auto& row : rows) {
        out << ' ' << x(row.step) << ',' << y(row.after);
    }
    out << R"(" fill="none" stroke="#1769aa" stroke-width="3" stroke-linejoin="round"/>)" << '\n'
        << "</g>\n</svg>\n";
}

} // namespace otis
