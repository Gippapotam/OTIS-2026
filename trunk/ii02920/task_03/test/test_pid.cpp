#include <gtest/gtest.h>
#include "simulation.h"
#include <limits>
#include <sstream>

TEST(PID, FirstSignal) {
    PIDController pid({});
    EXPECT_NEAR(pid.update(10), 12, 1e-12);
}

TEST(PID, UsesTwoPreviousErrors) {
    PIDController pid({0, 0, 0.5, 0.25});
    EXPECT_DOUBLE_EQ(pid.update(4), 8);
    EXPECT_DOUBLE_EQ(pid.update(3), -2);
    EXPECT_DOUBLE_EQ(pid.update(3), 0);
}

TEST(PID, IntegralScalesWithTime) {
    PIDController pid({0, 2, 0, 0.25});
    EXPECT_DOUBLE_EQ(pid.update(4), 2);
    EXPECT_DOUBLE_EQ(pid.update(4), 4);
    EXPECT_DOUBLE_EQ(pid.update(-2), 3);
}

TEST(PID, LimitsAndRecovery) {
    PIDController pid({0, 1, 0, 1, -2, 5});
    EXPECT_DOUBLE_EQ(pid.update(30), 5);
    EXPECT_DOUBLE_EQ(pid.update(-1), 4);
    EXPECT_DOUBLE_EQ(pid.update(-20), -2);
    EXPECT_DOUBLE_EQ(pid.update(1), -1);
}

TEST(PID, ResetClearsMemory) {
    PIDController pid({});
    double first = pid.update(8);
    pid.update(5);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.update(8), first);
}

TEST(PID, RejectsInvalidSettings) {
    EXPECT_THROW(PIDController({1, 1, 1, 0}), std::invalid_argument);
    EXPECT_THROW(PIDController({1, 1, 1, 1, 5, 5}), std::invalid_argument);
    EXPECT_THROW(PIDController({1, 1, 1, 1, 2, -2}), std::invalid_argument);
    EXPECT_THROW(PIDController({std::numeric_limits<double>::infinity()}), std::invalid_argument);
}

TEST(Plant, DelayIsExactlyTwoSteps) {
    Model1_10 plant(0, 0, 1);
    EXPECT_EQ(plant.next(7), 0);
    EXPECT_EQ(plant.next(3), 0);
    EXPECT_EQ(plant.next(0), 7);
    EXPECT_EQ(plant.next(0), 3);
}

TEST(Plant, ResetRestoresTemperatureAndHistory) {
    Model1_10 plant(0.5, 0.4, 0.1, 4);
    plant.next(15);
    plant.next(20);
    plant.reset();
    EXPECT_EQ(plant.value(), 4);
    EXPECT_EQ(plant.next(0), 2);
    EXPECT_EQ(plant.next(0), 1);
}

TEST(Plant, NonlinearSignAndSaturation) {
    Model2_5 plant(0, 0.4);
    EXPECT_DOUBLE_EQ(plant.next(0), 0);
    EXPECT_NEAR(plant.next(1), 0.252848223531423, 1e-14);
    EXPECT_NEAR(plant.next(-1), -0.252848223531423, 1e-14);
    EXPECT_NEAR(plant.next(100), 0.4, 1e-14);
    EXPECT_NEAR(plant.next(1e-14), 4e-15, 1e-27);
}

TEST(Plant, EulerWithConstantOffset) {
    Model3_10 plant(1, 0.5, 0.1);
    EXPECT_NEAR(plant.next(1), 0.15, 1e-14);
    EXPECT_NEAR(plant.next(1), 0.285, 1e-14);
    EXPECT_NEAR(plant.pole(), 0.9, 1e-14);
    EXPECT_THROW(Model3_10(1, 0.5, -1), std::invalid_argument);
}

TEST(Loop, FixedModeIncludesBothEndpoints) {
    Model1_10 plant(0.5, 0.4, 0.1);
    auto data = simulate(plant, {}, {0, Mode::Fixed, 30});
    ASSERT_EQ(data.size(), 31u);
    EXPECT_EQ(data.front().k, 0);
    EXPECT_EQ(data.back().k, 30);
    EXPECT_FALSE(data.back().u);
}

TEST(Loop, FirstFiveStepsByHand) {
    Model1_10 plant(0.5, 0.4, 0.1);
    auto data = simulate(plant, {}, {10, Mode::Fixed, 5});
    const double expected[] = {0, 4.8, 6.496, 8.96192, 9.6038784, 10.027450368};
    ASSERT_EQ(data.size(), 6u);
    for (int k = 0; k <= 5; ++k) {
        EXPECT_NEAR(data[k].y, expected[k], 1e-12) << "k = " << k;
        EXPECT_NEAR(data[k].e, 10 - expected[k], 1e-12);
    }
    EXPECT_NEAR(data[2].u.value(), 11.2848, 1e-12);
}

TEST(Loop, ToleranceStopsAtFirstHit) {
    Model1_10 plant(0.5, 0.4, 0.1);
    auto data = simulate(plant, {}, {10, Mode::UntilTolerance, 100, 0.05});
    ASSERT_EQ(data.back().k, 5);
    EXPECT_GE(std::abs(data[4].e), 0.05);
    EXPECT_LT(std::abs(data.back().e), 0.05);
}

TEST(Loop, ChecksInitialErrorBeforeApplyingControl) {
    Model3_10 plant(1, 0.5, 0.1, 10);
    auto data = simulate(plant, {1.5, 1.5, 0.05, 0.1}, {10, Mode::UntilTolerance, 20, 0.01});
    ASSERT_EQ(data.size(), 1u);
    EXPECT_FALSE(data.front().u);
    EXPECT_EQ(plant.value(), 10);
}

TEST(Loop, ToleranceIsStrictAndAbsolute) {
    Model1_10 plant(0, 0, 0, 1);
    auto data = simulate(plant, {}, {0, Mode::UntilTolerance, 10, 1});
    EXPECT_EQ(data.back().k, 1);
}

TEST(Loop, UnreachableTargetStopsAtLimit) {
    Model2_5 plant(0.5, 0.4);
    auto data = simulate(plant, {0.8, 1, 0.1, 1}, {10, Mode::UntilTolerance, 200, 0.01});
    EXPECT_EQ(data.back().k, 200);
    EXPECT_NEAR(data.back().y, 0.8, 1e-12);
    EXPECT_GT(data.back().e, 9);
}

TEST(Loop, NonlinearEquilibrium) {
    Model2_5 plant(0.5, 0.4);
    auto data = simulate(plant, {0.8, 1, 0.1, 1}, {0.5, Mode::Fixed, 100});
    EXPECT_NEAR(data.back().y, 0.5, 1e-10);
    EXPECT_NEAR(data[99].u.value(), -std::log(0.375), 1e-9);
}

TEST(Loop, EulerEquilibrium) {
    Model3_10 plant(1, 0.5, 0.1);
    auto data = simulate(plant, {1.5, 1.5, 0.05, 0.1}, {10, Mode::Fixed, 200});
    EXPECT_NEAR(data.back().y, 10, 1e-6);
    EXPECT_NEAR(data[199].u.value(), 9.5, 1e-6);
    EXPECT_DOUBLE_EQ(data.back().t, 20);
}

TEST(Loop, InvalidStopConditions) {
    Model1_10 plant(0.5, 0.4, 0.1);
    EXPECT_THROW(simulate(plant, {}, {10, Mode::Fixed, 0}), std::invalid_argument);
    EXPECT_THROW(simulate(plant, {}, {10, Mode::UntilTolerance, 10, 0}), std::invalid_argument);
}

TEST(Loop, DetectsOverflow) {
    Model1_10 plant(1e200, 0, 0, 1e200);
    EXPECT_THROW(simulate(plant, {}, {}), std::overflow_error);
}

TEST(Output, CSVHasNoExtraControlAtEndpoint) {
    Model1_10 plant(0, 1, 0);
    std::ostringstream csv;
    writeCSV(csv, simulate(plant, {1, 0, 0, 1}, {2, Mode::Fixed, 1}));
    EXPECT_EQ(csv.str(), "k,t,w,y,e,u\n0,0,2,0,2,2\n1,1,2,2,0,\n");
}

TEST(Output, ConsoleHeaderAndSixDecimals) {
    std::ostringstream out;
    printTable(out, {{0, 0, 10, 0, 10, 12}, {1, 1, 10, 10.027450368, -0.027450368, std::nullopt}});
    std::string line;
    std::istringstream table(out.str());
    std::getline(table, line);
    EXPECT_EQ(line, std::string(77, '='));
    std::getline(table, line);
    EXPECT_NE(line.find("ШАГ k"), std::string::npos);
    EXPECT_NE(line.find("СИГНАЛ u(k)"), std::string::npos);
    std::getline(table, line);
    EXPECT_EQ(line, std::string(77, '='));
    std::string value;
    for (const auto* expected : {"0.000000", "0.000000", "10.000000", "0.000000",
                                 "10.000000", "12.000000", "1.000000", "1.000000",
                                 "10.000000", "10.027450", "-0.027450", "-"}) {
        ASSERT_TRUE(table >> value);
        EXPECT_EQ(value, expected);
    }
}
