#include <gtest/gtest.h>
#include <cmath>
#include <memory>
#include <string>
#include "models.hpp"

// ============================================================
// ТЕСТ 1. Модель 1.10: линейная с задержкой
// ============================================================
TEST(ModelsTest, LinearModelCalculatesCorrectly)
{
    Model1_10 model(0.5, 2.0, 3.0);

    // Первый шаг: история управляющих воздействий ещё пуста, ожидаем 4.0
    const double first = model.calculateNext(4.0, 1.0, 0.1);
    EXPECT_DOUBLE_EQ(first, 4.0);

    // Второй шаг: запаздывающее воздействие всё ещё нулевое, ожидаем 6.0
    const double second = model.calculateNext(4.0, 2.0, 0.1);
    EXPECT_DOUBLE_EQ(second, 6.0);

    // Третий шаг: в силу вступает первое воздействие, ожидаем 5.0
    const double third = model.calculateNext(4.0, 0.0, 0.1);
    EXPECT_DOUBLE_EQ(third, 5.0);
}

// ============================================================
// ТЕСТ 2. Модель 1.10: эффект задержки на два шага
// ============================================================
TEST(ModelsTest, LinearModelShowsDelayEffect)
{
    Model1_10 model(0.0, 1.0, 1.0);

    // Подаём воздействие величиной пять, задержки ещё нет
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0, 5.0, 0.1), 5.0);

    // Воздействие снято, задержка ещё не сработала, результат нулевой
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0, 0.0, 0.1), 0.0);

    // Срабатывает запаздывающее воздействие, снова получаем пять
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0, 0.0, 0.1), 5.0);
}

// ============================================================
// ТЕСТ 3. Модель 1.10: сброс очищает историю
// ============================================================
TEST(ModelsTest, LinearModelResetClearsInputHistory)
{
    Model1_10 model(0.0, 1.0, 1.0);
    model.calculateNext(0.0, 5.0, 0.1);
    model.calculateNext(0.0, 7.0, 0.1);
    model.reset();

    // После сброса история очищена, поэтому результат нулевой
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0, 0.0, 0.1), 0.0);
}

// ============================================================
// ТЕСТ 4. Модель 2.4: нелинейная с логарифмом
// ============================================================
TEST(ModelsTest, NonlinearModelCalculatesCorrectly)
{
    Model2_4 model(2.0, 3.0);

    // Сравниваем результат с эталонным значением нелинейной формулы
    const double result = model.calculateNext(1.0, 1.0, 0.1);
    const double expected = 2.0 * std::cos(1.0) + 3.0 * std::log(2.0);
    EXPECT_NEAR(result, expected, 1e-9);
}

// ============================================================
// ТЕСТ 5. Модель 2.4: отрицательное воздействие берётся по модулю
// ============================================================
TEST(ModelsTest, NonlinearModelHandlesNegativeInput)
{
    Model2_4 model(0.0, 1.0);

    // Отрицательное воздействие входит в логарифм по абсолютной величине
    const double result = model.calculateNext(0.0, -5.0, 0.1);
    EXPECT_NEAR(result, std::log(6.0), 1e-9);

    // Положительное воздействие той же величины даёт тот же результат
    model.reset();
    const double sameResult = model.calculateNext(0.0, 5.0, 0.1);
    EXPECT_NEAR(sameResult, std::log(6.0), 1e-9);
}

// ============================================================
// ТЕСТ 6. Модель 3.8: явный метод Эйлера
// ============================================================
TEST(ModelsTest, DifferentialModelUsesEulerMethod)
{
    Model3_8 model(1.0, 1.0, 1.0);

    // Один шаг метода Эйлера должен привести к значению 1.7
    const double result = model.calculateNext(2.0, 3.0, 0.1);
    EXPECT_DOUBLE_EQ(result, 1.7);
}

// ============================================================
// ТЕСТ 7. Модель 3.8: квадратичный член замедляет рост
// ============================================================
TEST(ModelsTest, DifferentialModelQuadraticTermSlowsGrowth)
{
    // Вариант модели без квадратичного члена
    Model3_8 withoutQuad(1.0, 0.0, 1.0);
    const double y1 = withoutQuad.calculateNext(2.0, 3.0, 0.1);

    // Вариант модели с квадратичным членом
    Model3_8 withQuad(1.0, 1.0, 1.0);
    const double y2 = withQuad.calculateNext(2.0, 3.0, 0.1);

    // Квадратичный член уменьшает производную, поэтому второй результат меньше
    EXPECT_LT(y2, y1);
}

// ============================================================
// ТЕСТ 8. Все модели возвращают корректные названия
// ============================================================
TEST(ModelsTest, AllModelsReturnCorrectNames)
{
    const Model1_10 m1(0.5, 1.0, 0.2);
    const Model2_4  m2(1.0, 1.0);
    const Model3_8  m3(1.0, 0.0, 1.0);

    EXPECT_EQ(m1.getName(), "Model 1.10 - Distributed Control Window Model");
    EXPECT_EQ(m2.getName(), "Model 2.4 - Logarithmic Multi-Variable Interaction");
    EXPECT_EQ(m3.getName(), "Model 3.8 - Combined Linear-Quadratic Decay");
}

// ============================================================
// ТЕСТ 9. Полиморфизм: вызов через указатель на базовый класс
// ============================================================
TEST(ModelsTest, PolymorphicCallThroughBasePointer)
{
    // Создаём объект производного класса через указатель на базовый
    std::unique_ptr<Model> model = std::make_unique<Model3_8>(1.0, 0.0, 2.0);

    // Виртуальный вызов должен привести к реализации Model3_8
    const double result = model->calculateNext(4.0, 3.0, 0.1);
    EXPECT_NEAR(result, 4.2, 1e-9);
    EXPECT_EQ(model->getName(), "Model 3.8 - Combined Linear-Quadratic Decay");
}