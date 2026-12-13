#include "models.hpp"
#include "plot.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace otis;

struct DelayedCase {
    double a;
    double b;
    std::size_t delay;
    double initial;
    SignalKind signal;
    double amplitude;
    std::vector<double> expected;
};

class DelayedSteps : public testing::TestWithParam<DelayedCase> {};

TEST_P(DelayedSteps, MatchesKnownSteps) {
    const auto& p = GetParam();
    const DelayedInputModel model(p.a, p.b, p.delay);
    const auto rows = simulate(model, makeSignal(p.signal, p.amplitude), p.initial, p.expected.size());
    ASSERT_EQ(rows.size(), p.expected.size());

    double previous = p.initial;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        SCOPED_TRACE(i + 1);
        EXPECT_EQ(rows[i].step, i + 1);
        EXPECT_NEAR(rows[i].before, previous, 1e-12);
        EXPECT_NEAR(rows[i].after, p.expected[i], 1e-12);
        previous = p.expected[i];
    }
}

INSTANTIATE_TEST_SUITE_P(Variant21, DelayedSteps, testing::Values(
    DelayedCase{0.5, 2.0, 2, 0.0, SignalKind::constant, 1.0, {0, 0, 2, 3, 3.5}},
    DelayedCase{0.5, 2.0, 1, 0.0, SignalKind::impulse, 1.0, {0, 2, 1, 0.5, 0.25}},
    DelayedCase{0.0, 2.0, 1, 0.0, SignalKind::harmonic, 1.0,
                {0, 0, 2 * std::sin(1.0), 2 * std::sin(2.0), 2 * std::sin(3.0)}},
    DelayedCase{0.9, 2.0, 7, 0.0, SignalKind::constant, 0.0, {0, 0, 0, 0}},
    DelayedCase{0.5, 1.0, 7, 8.0, SignalKind::constant, 1.0, {4, 2, 1, 0.5}}
));

struct EquilibriumCase {
    double a;
    double b;
    std::size_t delay;
    double initial;
    double input;
    double expectedLimit;
};

class DelayedConvergence : public testing::TestWithParam<EquilibriumCase> {};

TEST_P(DelayedConvergence, ApproachesAnalyticalEquilibrium) {
    const auto& p = GetParam();
    const DelayedInputModel model(p.a, p.b, p.delay);
    const auto rows = simulate(model, makeSignal(SignalKind::constant, p.input), p.initial, 40);

    // Check the tail as well as the last sample, especially for alternating transients.
    for (std::size_t i = 35; i < rows.size(); ++i) {
        EXPECT_NEAR(rows[i].after, p.expectedLimit, 1e-8);
    }
}

INSTANTIATE_TEST_SUITE_P(ConstantInputs, DelayedConvergence, testing::Values(
    EquilibriumCase{0.5, 2.0, 2, 0.0, 1.0, 4.0},
    EquilibriumCase{-0.5, 3.0, 3, 5.0, 1.0, 2.0},
    EquilibriumCase{0.25, 0.75, 1, 5.0, -2.0, -2.0}
));

struct StabilityCase {
    double a;
    Stability status;
    const char* message;
};

class StabilityChecks : public testing::TestWithParam<StabilityCase> {};

TEST_P(StabilityChecks, FindsRootAndPrintsStatus) {
    const auto& p = GetParam();
    const auto result = analyzeStability(p.a);
    EXPECT_DOUBLE_EQ(result.root, p.a);
    EXPECT_EQ(result.status, p.status);

    std::ostringstream output;
    printStability(output, result);
    EXPECT_NE(output.str().find("z - a = 0"), std::string::npos);
    EXPECT_NE(output.str().find(p.message), std::string::npos);
    EXPECT_EQ(output.str().find("Warning:") == std::string::npos, p.status == Stability::stable);
}

INSTANTIATE_TEST_SUITE_P(UnitCircle, StabilityChecks, testing::Values(
    StabilityCase{0.0, Stability::stable, "Asymptotically stable"},
    StabilityCase{0.999, Stability::stable, "Asymptotically stable"},
    StabilityCase{-0.999, Stability::stable, "Asymptotically stable"},
    StabilityCase{1.0, Stability::boundary, "stability boundary"},
    StabilityCase{-1.0, Stability::boundary, "stability boundary"},
    StabilityCase{1.1, Stability::unstable, "unstable model"},
    StabilityCase{-1.1, Stability::unstable, "unstable model"}
));

TEST(DelayedModel, ResponseGrowsForUnstableDemoParameters) {
    const auto rows = simulate(DelayedInputModel(1.1, 2, 2), makeSignal(SignalKind::constant), 0, 20);
    EXPECT_DOUBLE_EQ(rows[1].after, 0.0);
    EXPECT_DOUBLE_EQ(rows[2].after, 2.0);
    EXPECT_NEAR(rows.back().after, 91.19834626984468, 1e-10);
    EXPECT_GT(rows.back().after, rows[rows.size() - 2].after);
}

struct RelayCase {
    double y;
    double u;
    double epsilon;
    double expected;
};

class RelaySteps : public testing::TestWithParam<RelayCase> {};

TEST_P(RelaySteps, SelectsCorrectSideOfHysteresis) {
    const auto& p = GetParam();
    const RelayModel model(0.5, 2, p.epsilon);
    const auto rows = simulate(model, [&](std::size_t) { return p.u; }, p.y, 1);
    EXPECT_DOUBLE_EQ(rows.front().after, p.expected);
}

INSTANTIATE_TEST_SUITE_P(Thresholds, RelaySteps, testing::Values(
    RelayCase{2, 0.25, 0.25, 3},
    RelayCase{-2, 0.25, 0.25, -3},
    RelayCase{2, -0.25, 0.25, 3},
    RelayCase{-2, -0.25, 0.25, -3},
    RelayCase{0, 0.25, 0.25, -2},
    RelayCase{0, -0.25, 0.25, -2},
    RelayCase{2, -0.26, 0.25, -1},
    RelayCase{-2, 0.26, 0.25, 1},
    RelayCase{2, 0, 0.25, 3},
    RelayCase{0, 0, 0, -2}
));

TEST(RelayModel, ImpulseChangesTheSignOfTheState) {
    const auto rows = simulate(RelayModel(0.5, 1, 0.25), makeSignal(SignalKind::impulse), -1, 3);
    EXPECT_DOUBLE_EQ(rows[0].after, 0.5);
    EXPECT_DOUBLE_EQ(rows[1].after, 1.25);
    EXPECT_DOUBLE_EQ(rows[2].after, 1.625);
}

constexpr double halfPi = 1.57079632679489661923;

struct EulerCase {
    double b;
    double dt;
    double initial;
    double input;
    double exactSlope;
    std::size_t steps;
};

class EulerSteps : public testing::TestWithParam<EulerCase> {};

TEST_P(EulerSteps, MatchesExactSolutionWithConstantInput) {
    const auto& p = GetParam();
    const DifferentialModel model(p.b, p.dt);
    const auto rows = simulate(model, [&](std::size_t) { return p.input; }, p.initial, p.steps);
    for (const auto& row : rows) {
        const double time = static_cast<double>(row.step) * p.dt;
        EXPECT_NEAR(row.after, p.initial + p.exactSlope * time, 1e-12);
    }
}

INSTANTIATE_TEST_SUITE_P(ExactSolutions, EulerSteps, testing::Values(
    EulerCase{2, 0.25, 1, halfPi, 2, 4},
    EulerCase{3, 0.1, -1, -halfPi, -3, 10},
    EulerCase{4, 0.25, 0, 0, 0, 5}
));

class EulerConvergence : public testing::TestWithParam<std::size_t> {};

TEST_P(EulerConvergence, HalvingTimeStepReducesErrorAtTheSameTime) {
    const double b = 2;
    const double initial = 1;
    const double exact = initial + b * (1 - std::cos(1.0));
    const auto error = [&](std::size_t steps) {
        const double dt = 1.0 / static_cast<double>(steps);
        const DifferentialModel model(b, dt);
        // Feed u(t) = t to compare with the exact integral of b * sin(t).
        const auto rows = simulate(model, [dt](std::size_t tau) {
            return static_cast<double>(tau) * dt;
        }, initial, steps);
        return std::abs(rows.back().after - exact);
    };

    const double coarse = error(GetParam());
    const double fine = error(2 * GetParam());
    EXPECT_GT(coarse, 0);
    EXPECT_LT(fine, 0.6 * coarse);
}

INSTANTIATE_TEST_SUITE_P(FixedEndTime, EulerConvergence, testing::Values(4, 8, 16));

TEST(SignalChecks, ProducesConstantImpulseAndHarmonicValues) {
    const auto constant = makeSignal(SignalKind::constant, -2);
    const auto impulse = makeSignal(SignalKind::impulse);
    const auto harmonic = makeSignal(SignalKind::harmonic);
    EXPECT_DOUBLE_EQ(constant(0), -2);
    EXPECT_DOUBLE_EQ(constant(4), -2);
    EXPECT_DOUBLE_EQ(impulse(0), 1);
    EXPECT_DOUBLE_EQ(impulse(1), 0);
    EXPECT_DOUBLE_EQ(harmonic(0), 0);
    EXPECT_NEAR(harmonic(1), 0.8414709848078965, 1e-12);
    EXPECT_THROW(makeSignal(static_cast<SignalKind>(0)), std::invalid_argument);
}

TEST(SimulationChecks, RejectsInvalidParameters) {
    EXPECT_THROW(DelayedInputModel(0.5, 2, 0), std::invalid_argument);
    EXPECT_THROW(RelayModel(0.5, 2, -1), std::invalid_argument);
    EXPECT_THROW(DifferentialModel(2, 0), std::invalid_argument);
    EXPECT_THROW(analyzeStability(std::numeric_limits<double>::infinity()), std::invalid_argument);
    const DifferentialModel model(2, 0.5);
    EXPECT_THROW(simulate(model, makeSignal(SignalKind::constant), 0, 0), std::invalid_argument);
}

TEST(SimulationChecks, RejectsNonFiniteInputOrOutput) {
    const double infinite = std::numeric_limits<double>::infinity();
    const double largest = std::numeric_limits<double>::max();
    const DelayedInputModel model(2, 1, 1);
    EXPECT_THROW(simulate(model, makeSignal(SignalKind::constant, infinite), 0, 1), std::domain_error);
    EXPECT_THROW(simulate(model, makeSignal(SignalKind::constant, 0), largest, 1), std::overflow_error);
}

TEST(PlotChecks, ShowsAnalyticalLimitWhenProvided) {
    std::ostringstream svg;
    const auto rows = simulate(DelayedInputModel(0.5, 2, 2), makeSignal(SignalKind::constant), 0, 20);
    writeSvg(svg, rows, 4.0);
    EXPECT_NE(svg.str().find("Equilibrium y = 4"), std::string::npos);
    EXPECT_NE(svg.str().find("<polyline"), std::string::npos);
}

TEST(PlotChecks, HandlesAFlatResponseAndRejectsEmptyData) {
    std::ostringstream svg;
    writeSvg(svg, {{1, 0, 0, 0}}, std::nullopt);
    EXPECT_EQ(svg.str().find("Equilibrium"), std::string::npos);
    EXPECT_EQ(svg.str().find("nan"), std::string::npos);
    EXPECT_THROW(writeSvg(svg, {}, std::nullopt), std::invalid_argument);
}

} // namespace
