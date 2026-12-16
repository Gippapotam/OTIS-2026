/** @file
 *  @brief Параметры эксперимента и формат результатов.
 */
#pragma once
#include "Model.h"
#include "PIDController.h"
#include <iosfwd>
#include <optional>
#include <vector>

/// Режимы А и Б.
enum class Mode { Fixed, UntilTolerance };

/// В режиме А steps задаёт число переходов, в режиме Б ограничивает длительность.
struct Experiment {
    double target = 10;       ///< Заданная температура.
    Mode mode = Mode::Fixed;  ///< Правило остановки.
    int steps = 30;           ///< Максимальное число переходов.
    double epsilon = 0.05;    ///< Допустимая абсолютная ошибка для режима Б.
};

/// Одна строка таблицы. Последняя строка не содержит нового управления.
struct Sample {
    int k;                    ///< Номер отсчёта.
    double t;                 ///< Момент времени.
    double w;                 ///< Задание.
    double y;                 ///< Температура до воздействия.
    double e;                 ///< Ошибка w - y.
    std::optional<double> u;  ///< Воздействие на интервале от k до k+1.
};

/// Моделирует замкнутый контур с начального состояния объекта.
std::vector<Sample> simulate(Model& model, const PIDSettings& settings, Experiment experiment);
/// Сохраняет все отсчёты без округления до экранной точности.
void writeCSV(std::ostream& out, const std::vector<Sample>& data);
/// Выводит выровненную таблицу, сокращая длинные расчёты только на экране.
void printTable(std::ostream& out, const std::vector<Sample>& data);
