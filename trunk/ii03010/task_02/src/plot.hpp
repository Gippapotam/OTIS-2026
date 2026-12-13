#pragma once

#include "models.hpp"

#include <iosfwd>
#include <optional>
#include <vector>

namespace otis {

void writeSvg(std::ostream& output, const std::vector<SimulationRow>& rows,
              std::optional<double> equilibrium);

} // namespace otis
