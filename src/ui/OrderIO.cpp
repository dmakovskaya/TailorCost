#include "MainWindow.h"
#include "MainWindowHelpers.h"
#include "../catalog/Catalog.h"
#include "../models/Service.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>
#include <QJsonParseError>
#include <memory>

using namespace MainWindowHelpers;

void MainWindow::saveOrders() const
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appData.isEmpty()) {
        qWarning() << "TailorCost: не удалось определить папку для сохранения заявок.";
        return;
    }
    QDir().mkpath(appData);

    QJsonArray array;
    for (const auto &order : m_orders) {
        if (!order || !order->product() || !order->service()) continue;
        QJsonObject obj;
        obj["customerName"] = order->customerName();
        obj["customerPhone"] = order->customerPhone();
        obj["customerWishes"] = order->customerWishes();
        obj["productId"] = order->product()->id();
        obj["materialId"] = order->material().id;
        obj["service"] = order->service()->name();
        obj["materialQuantity"] = order->materialQuantityMeters();
        obj["materialSource"] = static_cast<int>(order->materialSource());
        obj["urgency"] = static_cast<int>(order->urgency());
        obj["complexity"] = static_cast<int>(order->complexity());
        obj["hasComplexity"] = order->hasComplexity();
        obj["preliminaryPrice"] = static_cast<double>(order->preliminaryPrice());
        obj["finalPrice"] = static_cast<double>(order->finalPrice());
        obj["customWorkPrice"] = static_cast<double>(order->customWorkPrice());
        obj["status"] = static_cast<int>(order->status());
        obj["requestDetails"] = order->requestDetails();
        obj["createdAt"] = dateTimeToJson(order->createdAt());
        obj["firstReadAt"] = dateTimeToJson(order->firstReadAt());
        obj["masterApprovedAt"] = dateTimeToJson(order->masterApprovedAt());
        obj["clientApprovedAt"] = dateTimeToJson(order->clientApprovedAt());
        obj["workStartedAt"] = dateTimeToJson(order->workStartedAt());
        obj["completedAt"] = dateTimeToJson(order->completedAt());
        obj["plannedStartDate"] = dateToJson(order->plannedStartDate());
        obj["plannedReadyFrom"] = dateToJson(order->plannedReadyFrom());
        obj["plannedReadyTo"] = dateToJson(order->plannedReadyTo());
        obj["rejectionReason"] = order->rejectionReason();

        QJsonArray operations;
        for (const auto &operation : order->additionalOperations()) {
            QJsonObject op;
            op["name"] = operation.name;
            op["description"] = operation.description;
            op["priceKopecks"] = static_cast<double>(operation.priceKopecks);
            op["recognized"] = operation.recognized;
            op["approvedByMaster"] = operation.approvedByMaster;
            operations.append(op);
        }
        obj["operations"] = operations;
        array.append(obj);
    }

    QFile file(appData + "/orders.json");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "TailorCost: не удалось сохранить заявки:" << file.errorString();
        return;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
}

void MainWindow::loadOrders()
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appData.isEmpty()) return;
    QFile file(appData + "/orders.json");
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) return;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        qWarning() << "TailorCost: файл заявок повреждён:" << parseError.errorString();
        return;
    }

    const auto &products = m_catalog->products();
    const auto &materials = m_catalog->materials();
    for (const QJsonValue &value : document.array()) {
        if (!value.isObject()) continue;
        const QJsonObject obj = value.toObject();

        std::shared_ptr<const Product> product;
        for (const auto &candidate : products)
            if (candidate->id() == obj["productId"].toString()) { product = candidate; break; }
        Material material;
        bool materialFound = false;
        for (const auto &candidate : materials)
            if (candidate.id == obj["materialId"].toString()) { material = candidate; materialFound = true; break; }
        if (!product || !materialFound) continue;

        const bool sewing = obj["service"].toString().contains("Пошив", Qt::CaseInsensitive);
        std::shared_ptr<const Service> service = sewing
            ? std::static_pointer_cast<const Service>(std::make_shared<SewingService>())
            : std::static_pointer_cast<const Service>(std::make_shared<RepairService>());

        auto order = std::make_shared<Order>(obj["customerName"].toString(), product, material,
                                             service, obj["materialQuantity"].toDouble());
        order->setCustomerPhone(obj["customerPhone"].toString());
        order->setCustomerWishes(obj["customerWishes"].toString());
        order->setMaterialSource(static_cast<MaterialSource>(obj["materialSource"].toInt()));
        order->setUrgency(static_cast<Urgency>(obj["urgency"].toInt()));
        if (obj["hasComplexity"].toBool())
            order->setComplexity(static_cast<Complexity>(obj["complexity"].toInt()));
        order->setPreliminaryPrice(static_cast<qint64>(obj["preliminaryPrice"].toDouble()));
        order->setFinalPrice(static_cast<qint64>(obj["finalPrice"].toDouble()));
        order->setCustomWorkPrice(static_cast<qint64>(obj["customWorkPrice"].toDouble()));
        order->setRequestDetails(obj["requestDetails"].toString());

        for (const QJsonValue &opValue : obj["operations"].toArray()) {
            const QJsonObject opObj = opValue.toObject();
            AdditionalOperation op;
            op.name = opObj["name"].toString();
            op.description = opObj["description"].toString();
            op.priceKopecks = static_cast<qint64>(opObj["priceKopecks"].toDouble());
            op.recognized = opObj["recognized"].toBool();
            op.approvedByMaster = opObj["approvedByMaster"].toBool();
            order->addAdditionalOperation(op);
        }

        const int statusValue = obj["status"].toInt(static_cast<int>(OrderStatus::New));
        const int maxStatus = static_cast<int>(OrderStatus::RejectedByClient);
        const auto status = static_cast<OrderStatus>(qBound(0, statusValue, maxStatus));
        order->restoreLifecycle(status,
            dateTimeFromJson(obj["createdAt"]),
            dateTimeFromJson(obj["firstReadAt"]),
            dateTimeFromJson(obj["masterApprovedAt"]),
            dateTimeFromJson(obj["clientApprovedAt"]),
            dateTimeFromJson(obj["workStartedAt"]),
            dateTimeFromJson(obj["completedAt"]),
            dateFromJson(obj["plannedStartDate"]),
            dateFromJson(obj["plannedReadyFrom"]),
            dateFromJson(obj["plannedReadyTo"]),
            obj["rejectionReason"].toString());
        m_orders.push_back(order);
    }
}
