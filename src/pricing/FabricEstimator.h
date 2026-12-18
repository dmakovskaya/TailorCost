#pragma once

#include <QString>

// Предварительная оценка расхода ткани в метрах.
// Ширина 150 см используется как базовая; для другой ширины
// оценка пропорционально корректируется.
class FabricEstimator
{
public:
    static double estimateMeters(const QString& productId,
                                 double garmentLengthCm,
                                 double sleeveLengthCm,
                                 double chestCircumferenceCm,
                                 double hipsCircumferenceCm,
                                 double waistCircumferenceCm,
                                 double fabricWidthCm = 150.0);
};
