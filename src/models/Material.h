
#pragma once

#include <QString>

enum class MaterialSource
{
    Customer,
    Atelier
};

struct Material
{
    QString id;
    QString name;
    qint64 pricePerMeterKopecks = 0;
    double laborCoefficient = 1.0;
};
