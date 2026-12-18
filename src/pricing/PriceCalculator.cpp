#include "PriceCalculator.h"

#include "../models/Product.h"
#include "../models/Service.h"

#include <cmath>
#include <limits>

namespace
{
qint64 roundedPrice(long double value)
{
    if (value <= 0.0L)
        return 0;

    const long double maxValue =
        static_cast<long double>(std::numeric_limits<qint64>::max());

    if (value >= maxValue)
        return std::numeric_limits<qint64>::max();

    return static_cast<qint64>(std::llround(value));
}
}

PriceBreakdown PriceCalculator::calculateBase(const Order& order)
{
    PriceBreakdown result;

    if (!order.service())
    {
        result.error = QStringLiteral("Не выбрана услуга.");
        return result;
    }

    const QString serviceName = order.service()->name();

    if (serviceName == QStringLiteral("Пошив"))
    {
        if (!order.product())
        {
            result.error = QStringLiteral("Для пошива не выбрано изделие.");
            return result;
        }

        result.laborKopecks = order.product()->basePriceKopecks();
    }
    else if (serviceName == QStringLiteral("Ремонт"))
    {
        // В текущей модели проекта отдельного списка тарифов ремонта нет.
        // Поэтому выбранные операции ремонта хранятся в additionalOperations
        // и суммируются как основная стоимость ремонтных работ.
        if (order.additionalOperations().empty())
        {
            result.error = QStringLiteral(
                "Для расчёта ремонта добавьте хотя бы одну операцию.");
            return result;
        }
    }
    else
    {
        result.error = QStringLiteral("Неизвестный тип услуги.");
        return result;
    }

    for (const AdditionalOperation& operation : order.additionalOperations())
    {
        if (operation.priceKopecks < 0)
        {
            result.error = QStringLiteral(
                "Стоимость операции не может быть отрицательной.");
            return result;
        }

        if (serviceName == QStringLiteral("Ремонт"))
            result.laborKopecks += operation.priceKopecks;
        else
            result.additionalOperationsKopecks += operation.priceKopecks;
    }

    if (order.materialQuantityMeters() < 0.0)
    {
        result.error = QStringLiteral("Количество материала не может быть отрицательным.");
        return result;
    }

    if (order.materialSource() == MaterialSource::Atelier)
    {
        const Material material = order.material();
        if (material.pricePerMeterKopecks < 0)
        {
            result.error = QStringLiteral("Цена материала не может быть отрицательной.");
            return result;
        }

        result.atelierMaterialKopecks = roundedPrice(
            static_cast<long double>(material.pricePerMeterKopecks) *
            static_cast<long double>(order.materialQuantityMeters()));
    }

    result.urgencyCoefficient = urgencyCoefficient(order.urgency());
    return result;
}

PriceBreakdown PriceCalculator::calculatePreliminary(const Order& order)
{
    PriceBreakdown result = calculateBase(order);
    if (!result.isValid())
        return result;

    const long double subtotal =
        static_cast<long double>(result.laborKopecks) +
        static_cast<long double>(result.additionalOperationsKopecks) +
        static_cast<long double>(result.atelierMaterialKopecks);

    result.totalKopecks = roundedPrice(
        subtotal * static_cast<long double>(result.urgencyCoefficient));
    return result;
}

PriceBreakdown PriceCalculator::calculateFinal(
    const Order& order,
    qint64 customWorkKopecks)
{
    PriceBreakdown result = calculateBase(order);
    if (!result.isValid())
        return result;

    if (!order.hasComplexity())
    {
        result.error = QStringLiteral(
            "Мастер должен сначала указать уровень сложности заказа.");
        return result;
    }

    if (customWorkKopecks < 0)
    {
        result.error = QStringLiteral(
            "Стоимость нестандартной работы не может быть отрицательной.");
        return result;
    }

    result.customWorkKopecks = customWorkKopecks;
    result.complexityCoefficient = complexityCoefficient(order.complexity());

    const long double subtotal =
        static_cast<long double>(result.laborKopecks) +
        static_cast<long double>(result.additionalOperationsKopecks) +
        static_cast<long double>(result.atelierMaterialKopecks) +
        static_cast<long double>(result.customWorkKopecks);

    result.totalKopecks = roundedPrice(
        subtotal * static_cast<long double>(result.complexityCoefficient) *
        static_cast<long double>(result.urgencyCoefficient));
    return result;
}

double PriceCalculator::urgencyCoefficient(Urgency urgency)
{
    switch (urgency)
    {
    case Urgency::Ordinary:  return 1.0;
    case Urgency::Expedited: return 1.3;
    case Urgency::Express:   return 1.6;
    }
    return 1.0;
}

double PriceCalculator::complexityCoefficient(Complexity complexity)
{
    switch (complexity)
    {
    case Complexity::Simple: return 1.0;
    case Complexity::Medium: return 1.2;
    case Complexity::High:   return 1.5;
    }
    return 1.0;
}
