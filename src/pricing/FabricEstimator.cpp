#include "FabricEstimator.h"

#include <algorithm>
#include <QtGlobal>

double FabricEstimator::estimateMeters(const QString& productId,
                                       double garmentLengthCm,
                                       double sleeveLengthCm,
                                       double chestCircumferenceCm,
                                       double hipsCircumferenceCm,
                                       double waistCircumferenceCm,
                                       double fabricWidthCm)
{
    if (garmentLengthCm <= 0.0 || fabricWidthCm <= 0.0)
        return 0.0;

    double requiredCm = 0.0;
    if (productId.contains("dress")) {
        requiredCm = garmentLengthCm * 1.25
            + (sleeveLengthCm > 0.0 ? sleeveLengthCm * 0.65 : 0.0) + 25.0;
    } else if (productId.contains("trouser")) {
        requiredCm = garmentLengthCm * 1.20 + 25.0;
    } else if (productId.contains("skirt")) {
        requiredCm = garmentLengthCm * 1.15 + 25.0;
    } else if (productId.contains("shirt")) {
        requiredCm = garmentLengthCm * 1.20
            + (sleeveLengthCm > 0.0 ? sleeveLengthCm * 0.70 : 0.0) + 25.0;
    } else {
        requiredCm = garmentLengthCm * 1.85
            + (sleeveLengthCm > 0.0 ? sleeveLengthCm * 0.70 : 0.0) + 35.0;
    }

    const double largestCircumference = std::max(
        chestCircumferenceCm,
        std::max(hipsCircumferenceCm, waistCircumferenceCm));
    const double sizeFactor =
        1.0 + std::max(0.0, largestCircumference - 96.0) / 180.0;

    const double widthFactor = 150.0 / fabricWidthCm;
    const double estimate = (requiredCm * sizeFactor * widthFactor) / 100.0;
    return qBound(0.5, estimate, 12.0);
}
