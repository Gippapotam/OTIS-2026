/** @file
 *  @brief Расчёт обратной связи и вывод результатов.
 */
#include "simulation.h"
#include <iomanip>
#include <limits>
#include <ostream>
#include <string>

std::vector<Sample> simulate(Model& model, const PIDSettings& settings, Experiment experiment) {
    if (experiment.steps < 1 || experiment.steps > 100000 || !std::isfinite(experiment.target))
        throw std::invalid_argument("Проверьте задание и число шагов");
    if (experiment.mode == Mode::UntilTolerance &&
        (!std::isfinite(experiment.epsilon) || experiment.epsilon <= 0))
        throw std::invalid_argument("Допуск должен быть положительным");

    PIDController pid(settings);
    model.reset();
    std::vector<Sample> data;
    for (int k = 0; k <= experiment.steps; ++k) {
        double y = model.value();
        double error = experiment.target - y;
        double time = k * settings.dt;
        if (!std::isfinite(error) || !std::isfinite(time))
            throw std::overflow_error("Переполнение при моделировании");

        data.push_back({k, time, experiment.target, y, error, std::nullopt});
        if (k == experiment.steps ||
            (experiment.mode == Mode::UntilTolerance && std::abs(error) < experiment.epsilon))
            break;

        double u = pid.update(error);
        data.back().u = u;
        model.next(u);
    }
    return data;
}

void writeCSV(std::ostream& out, const std::vector<Sample>& data) {
    out << "k,t,w,y,e,u\n" << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const Sample& row : data) {
        out << row.k << ',' << row.t << ',' << row.w << ',' << row.y << ',' << row.e << ',';
        if (row.u.has_value()) out << *row.u;
        out << '\n';
    }
}

void printTable(std::ostream& out, const std::vector<Sample>& data) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    const std::string border(77, '=');
    out << border << '\n'
        << "       ШАГ k      ВРЕМЯ t    ЗАДАНИЕ w   ТЕМП. y(k)  ОШИБКА e(k)  СИГНАЛ u(k)\n"
        << border << '\n' << std::right << std::fixed << std::setprecision(6);

    const auto field = [&out](double value) {
        // Не показываем минус у значений, округляющихся до нуля.
        out << ' ' << std::setw(12) << (std::abs(value) < 0.0000005 ? 0.0 : value);
    };
    for (const Sample& row : data) {
        if (data.size() > 51 && row.k >= 15 && row.k < data.back().k - 4) {
            if (row.k == 15) out << "    ...   Все строки сохранены в result.csv\n";
            continue;
        }
        out << std::setw(12) << static_cast<double>(row.k);
        field(row.t);
        field(row.w);
        field(row.y);
        field(row.e);
        if (row.u.has_value()) field(*row.u);
        else out << std::setw(13) << "-";
        out << '\n';
    }
    out << border << '\n';
    out.flags(flags);
    out.precision(precision);
}
