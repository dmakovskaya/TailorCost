#pragma once

#include "../models/Order.h"

#include <QString>

// Детализация расчёта. Все денежные значения хранятся в копейках.
struct PriceBreakdown
{
    qint64 laborKopecks = 0;
    qint64 additionalOperationsKopecks = 0;
    qint64 atelierMaterialKopecks = 0;
    qint64 customWorkKopecks = 0;
    double urgencyCoefficient = 1.0;
    double complexityCoefficient = 1.0;
    qint64 totalKopecks = 0;
    QString error;

    bool isValid() const { return error.isEmpty(); }
};

class PriceCalculator
{
public:
    // Предварительная цена для клиента: известные работы + материал ателье,
    // умноженные на коэффициент срочности.
    static PriceBreakdown calculatePreliminary(const Order& order);

    // Итоговая цена: известные работы + материал ателье + работа,
    // оценённая мастером вручную; применяются сложность и срочность.
    static PriceBreakdown calculateFinal(
        const Order& order,
        qint64 customWorkKopecks = 0);

    static double urgencyCoefficient(Urgency urgency);
    static double complexityCoefficient(Complexity complexity);

private:
    static PriceBreakdown calculateBase(const Order& order);
};
