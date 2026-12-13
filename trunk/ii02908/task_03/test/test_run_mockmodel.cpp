#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cstdio>
#include "models.h"
#include "pid.h"

using ::testing::_;
using ::testing::Return;
using ::testing::InSequence;
using ::testing::NiceMock;

// ---------- Mock-модель ----------
class MockModel : public Model {
public:
    MOCK_METHOD(double, step, (double u), (override));
    MOCK_METHOD(void,   reset, (),         (override));
};

// ---------- Mock-ПИД ----------
class MockPID : public PIDController {
public:

    MockPID() : PIDController(1.0, 0.0, 0.0, -100.0, 100.0) {}
    MOCK_METHOD(double, calculate, (double error, double dt), (override));
};

// ============================================================
// Режим A: фиксированное количество шагов
// ============================================================
TEST(RunSimulationModeA, CallsResetOnceAndStepsNTimes) {
    NiceMock<MockModel> mockModel;
    NiceMock<MockPID>   mockPid;

    EXPECT_CALL(mockModel, reset()).Times(1);
    EXPECT_CALL(mockModel, step(_)).Times(5).WillRepeatedly(Return(0.0));
    EXPECT_CALL(mockPid, calculate(_, _)).Times(5).WillRepeatedly(Return(0.0));

    runSimulation(&mockModel, &mockPid, 5,
                  SimulationMode::ModeA_FixedSteps,
                  /*setpoint=*/1.0, /*epsilon=*/0.0,
                  "modeA_test.csv");

    std::remove("modeA_test.csv");
}

// Проверка, что в ПИД передаётся корректная ошибка = setpoint - y
TEST(RunSimulationModeA, PassesCorrectErrorToPID) {
    NiceMock<MockModel> mockModel;
    NiceMock<MockPID>   mockPid;

    InSequence seq;
    EXPECT_CALL(mockModel, reset());

    // Итерация 1: y=0, ошибка = 5.0 - 0 = 5.0
    EXPECT_CALL(mockPid, calculate(5.0, _)).WillOnce(Return(0.0));
    // Модель делает шаг и возвращает 2.0
    EXPECT_CALL(mockModel, step(_)).WillOnce(Return(2.0));

    // Итерация 2: y=2.0, ошибка = 5.0 - 2.0 = 3.0
    EXPECT_CALL(mockPid, calculate(3.0, _)).WillOnce(Return(0.0));
    // Модель делает шаг и возвращает 3.0
    EXPECT_CALL(mockModel, step(_)).WillOnce(Return(3.0));

    runSimulation(&mockModel, &mockPid, 2,
                  SimulationMode::ModeA_FixedSteps,
                  /*setpoint=*/5.0, 0.0,
                  "modeA_error.csv");

    std::remove("modeA_error.csv");
}

// ============================================================
// Режим B: до достижения точности
// ============================================================
TEST(RunSimulationModeB, StopsWhenErrorBelowEpsilon) {
    NiceMock<MockModel> mockModel;
    NiceMock<MockPID>   mockPid;

    EXPECT_CALL(mockModel, reset()).Times(1);
    EXPECT_CALL(mockPid, calculate(_, _)).WillRepeatedly(Return(0.0));

    // Модель: 8.0, 9.0, 9.9 — на третьем шаге |setpoint - y| = |10 - 9.9| = 0.1 <= 0.1
    {
        InSequence seq;
        EXPECT_CALL(mockModel, step(_)).WillOnce(Return(8.0));
        EXPECT_CALL(mockModel, step(_)).WillOnce(Return(9.0));
        EXPECT_CALL(mockModel, step(_)).WillOnce(Return(9.9));
        // 4-го шага быть не должно — цикл выйдет досрочно
    }

    runSimulation(&mockModel, &mockPid, /*n=*/100,
                  SimulationMode::ModeB_UntilSettled,
                  /*setpoint=*/10.0, /*epsilon=*/0.1,
                  "modeB_settle.csv");

    std::remove("modeB_settle.csv");
}

TEST(RunSimulationModeB, StopsAtSafetyLimitIfNotSettled) {
    NiceMock<MockModel> mockModel;
    NiceMock<MockPID>   mockPid;

    EXPECT_CALL(mockModel, reset()).Times(1);
    EXPECT_CALL(mockPid, calculate(_, _)).WillRepeatedly(Return(0.0));
    // Модель всегда далека от уставки
    EXPECT_CALL(mockModel, step(_)).Times(10).WillRepeatedly(Return(0.0));

    runSimulation(&mockModel, &mockPid, /*n=*/10,
                  SimulationMode::ModeB_UntilSettled,
                  /*setpoint=*/100.0, /*epsilon=*/0.001,
                  "modeB_limit.csv");

    std::remove("modeB_limit.csv");
}

// ============================================================
// Проверка корректности CSV-файла
// ============================================================
TEST(RunSimulationIO, WritesCsvWithHeaderAndRows) {
    NiceMock<MockModel> mockModel;
    NiceMock<MockPID>   mockPid;

    EXPECT_CALL(mockModel, reset());
    EXPECT_CALL(mockPid, calculate(_, _)).WillRepeatedly(Return(7.0));
    EXPECT_CALL(mockModel, step(_)).WillRepeatedly(Return(42.0));

    const std::string fname = "csv_format_test.csv";
    runSimulation(&mockModel, &mockPid, 3,
                  SimulationMode::ModeA_FixedSteps,
                  /*setpoint=*/1.0, 0.0, fname);

    std::ifstream fin(fname);
    ASSERT_TRUE(fin.is_open());

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(fin, line)) lines.push_back(line);

    // 1 заголовок + 3 строки данных
    ASSERT_EQ(lines.size(), 4u);
    EXPECT_EQ(lines[0], "Step,u,y,error,setpoint");

    // Первая строка данных: Step=0, u=7.0, y=42.0, error=1-0=1.0, setpoint=1.0
    std::stringstream ss(lines[1]);
    std::string field;
    std::vector<std::string> fields;
    while (std::getline(ss, field, ',')) fields.push_back(field);

    ASSERT_EQ(fields.size(), 5u);
    EXPECT_EQ(fields[0], "0");
    EXPECT_DOUBLE_EQ(std::stod(fields[1]), 7.0);
    EXPECT_DOUBLE_EQ(std::stod(fields[2]), 42.0);
    EXPECT_DOUBLE_EQ(std::stod(fields[3]), 1.0);
    EXPECT_DOUBLE_EQ(std::stod(fields[4]), 1.0);

    fin.close();
    std::remove(fname.c_str());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
