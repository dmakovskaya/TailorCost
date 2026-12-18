#include <QtTest>

#include "../src/models/Order.h"
#include "../src/models/Product.h"
#include "../src/models/Service.h"
#include "../src/pricing/PriceCalculator.h"
#include "../src/pricing/FabricEstimator.h"

class TailorCostCoreTests : public QObject
{
    Q_OBJECT

private slots:
    void preliminarySewingPriceUsesAtelierMaterialAndUrgency()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 2.0);
        order.setUrgency(Urgency::Expedited);

        const PriceBreakdown result = PriceCalculator::calculatePreliminary(order);

        QVERIFY(result.isValid());
        QCOMPARE(result.laborKopecks, qint64(350000));
        QCOMPARE(result.atelierMaterialKopecks, qint64(100000));
        QCOMPARE(result.totalKopecks, qint64(585000));
    }

    void customerMaterialIsNotIncludedInPrice()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 2.0);
        order.setMaterialSource(MaterialSource::Customer);

        const PriceBreakdown result = PriceCalculator::calculatePreliminary(order);

        QVERIFY(result.isValid());
        QCOMPARE(result.atelierMaterialKopecks, qint64(0));
        QCOMPARE(result.totalKopecks, qint64(350000));
    }

    void repairPriceSumsSelectedOperations()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<RepairService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 0.0);
        order.setUrgency(Urgency::Express);
        order.addAdditionalOperation({"Укоротить брюки", "", 50000, true, false});
        order.addAdditionalOperation({"Ремонт шва", "", 30000, true, false});

        const PriceBreakdown result = PriceCalculator::calculatePreliminary(order);

        QVERIFY(result.isValid());
        QCOMPARE(result.laborKopecks, qint64(80000));
        QCOMPARE(result.totalKopecks, qint64(128000));
    }

    void finalPriceIncludesComplexityAndCustomWork()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 2.0);
        order.setUrgency(Urgency::Expedited);
        order.setComplexity(Complexity::High);

        const PriceBreakdown result = PriceCalculator::calculateFinal(order, 50000);

        QVERIFY(result.isValid());
        QCOMPARE(result.customWorkKopecks, qint64(50000));
        QCOMPARE(result.totalKopecks, qint64(975000));
    }

    void invalidRepairWithoutOperationsIsRejected()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<RepairService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 0.0);

        const PriceBreakdown result = PriceCalculator::calculatePreliminary(order);

        QVERIFY(!result.isValid());
        QVERIFY(!result.error.isEmpty());
    }

    void finalPriceRequiresMasterComplexity()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 0.0);

        const PriceBreakdown result = PriceCalculator::calculateFinal(order, 0);

        QVERIFY(!result.isValid());
        QVERIFY(result.error.contains("сложности"));
    }

    void negativeCustomWorkPriceIsRejected()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 0.0);
        order.setComplexity(Complexity::Simple);

        const PriceBreakdown result = PriceCalculator::calculateFinal(order, -1);

        QVERIFY(!result.isValid());
    }

    void fabricEstimateChangesWithWidthAndGarmentType()
    {
        const double dress150 = FabricEstimator::estimateMeters(
            "dress", 100.0, 60.0, 90.0, 95.0, 70.0, 150.0);
        const double dress120 = FabricEstimator::estimateMeters(
            "dress", 100.0, 60.0, 90.0, 95.0, 70.0, 120.0);
        const double trousers150 = FabricEstimator::estimateMeters(
            "trousers", 100.0, 0.0, 0.0, 95.0, 70.0, 150.0);

        QVERIFY(dress150 > 0.0);
        QVERIFY(dress120 > dress150);
        QVERIFY(dress150 != trousers150);
    }

    void fabricEstimateRejectsMissingLengthOrWidth()
    {
        QCOMPARE(FabricEstimator::estimateMeters(
                     "dress", 0.0, 60.0, 90.0, 95.0, 70.0, 150.0), 0.0);
        QCOMPARE(FabricEstimator::estimateMeters(
                     "dress", 100.0, 60.0, 90.0, 95.0, 70.0, 0.0), 0.0);
    }

    void orderLifecycleAndReadyDateRange()
    {
        auto product = std::make_shared<Dress>(350000);
        auto service = std::make_shared<SewingService>();
        Material material{"cotton", "Хлопок", 50000, 1.0};
        Order order("Анна", product, material, service, 1.0);

        order.markRead();
        QCOMPARE(order.status(), OrderStatus::UnderReview);
        QVERIFY(order.firstReadAt().isValid());

        order.setComplexity(Complexity::Medium);
        order.approveByMaster();
        QCOMPARE(order.status(), OrderStatus::AwaitingClientApproval);
        QVERIFY(order.masterApprovedAt().isValid());

        order.approveByClient();
        QCOMPARE(order.status(), OrderStatus::InProgress);
        QVERIFY(order.clientApprovedAt().isValid());

        const QDate start(2026, 12, 12);
        order.setUrgency(Urgency::Expedited);
        order.setPlannedStartDate(start);
        QCOMPARE(order.plannedReadyFrom(), start.addDays(2));
        QCOMPARE(order.plannedReadyTo(), start.addDays(4));
    }
};

QTEST_APPLESS_MAIN(TailorCostCoreTests)
#include "test_core.moc"
