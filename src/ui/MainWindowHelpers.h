#pragma once

#include "../models/Order.h"

#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QJsonValue>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QStringList>
#include <QVBoxLayout>

namespace MainWindowHelpers {
inline QFrame *makeCard(const QString &title, QVBoxLayout *parentLayout)
{
    auto *card = new QFrame;
    card->setObjectName("card");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 20);
    layout->setSpacing(12);
    auto *heading = new QLabel(title);
    heading->setObjectName("sectionTitle");
    layout->addWidget(heading);
    parentLayout->addWidget(card);
    return card;
}

inline QString money(qint64 kopecks)
{
    return QString::number(static_cast<double>(kopecks) / 100.0, 'f', 2) + " ₽";
}

inline QString dateTimeToJson(const QDateTime &value)
{
    return value.isValid() ? value.toString(Qt::ISODateWithMs) : QString();
}

inline QDateTime dateTimeFromJson(const QJsonValue &value)
{
    return value.toString().isEmpty() ? QDateTime()
                                      : QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
}

inline QString dateToJson(const QDate &value)
{
    return value.isValid() ? value.toString(Qt::ISODate) : QString();
}

inline QDate dateFromJson(const QJsonValue &value)
{
    return value.toString().isEmpty() ? QDate()
                                     : QDate::fromString(value.toString(), Qt::ISODate);
}

inline qint64 operationPriceFromText(const QString &text)
{
    if (text.contains("1 200")) {
        return 120000;
    }
    if (text.contains("900")) {
        return 90000;
    }
    if (text.contains("800")) {
        return 80000;
    }
    if (text.contains("600")) {
        return 60000;
    }
    if (text.contains("500")) {
        return 50000;
    }
    if (text.contains("400")) {
        return 40000;
    }
    if (text.contains("350")) {
        return 35000;
    }
    if (text.contains("300")) {
        return 30000;
    }
    if (text.contains("250")) {
        return 25000;
    }
    if (text.contains("180")) {
        return 18000;
    }
    if (text.contains("150")) {
        return 15000;
    }
    if (text.contains("120")) {
        return 12000;
    }
    if (text.contains("100")) {
        return 10000;
    }
    return 0;
}

inline void appendCheckedOperations(Order &order,
                             QListWidget *list,
                             const QString &operationPrefix,
                             const QString &detailsPrefix,
                             bool customerProvidesHardware,
                             QStringList *details = nullptr)
{
    if (!list) return;

    for (int index = 0; index < list->count(); ++index) {
        auto *item = list->item(index);
        if (item->checkState() != Qt::Checked) continue;

        AdditionalOperation operation;
        operation.name = operationPrefix.isEmpty()
            ? item->text()
            : operationPrefix + ": " + item->text();
        operation.priceKopecks = item->data(Qt::UserRole).toLongLong();

        if (operation.priceKopecks == 0) {
            operation.priceKopecks = operationPriceFromText(item->text());
        }
        if (operationPrefix == "Фурнитура" && customerProvidesHardware) {
            operation.priceKopecks = 0;
        }

        operation.recognized = true;
        order.addAdditionalOperation(operation);

        if (details) {
            details->append(detailsPrefix + ": " + item->text());
        }
    }
}

inline QString masterOrderDetailsText(const Order &order)
{
    QString info = "Клиент: " + order.customerName()
        + "\nТелефон: " + order.customerPhone()
        + "\nПредварительная цена: " + money(order.preliminaryPrice())
        + "\nСоздана: " + order.createdAt().toString("dd.MM.yyyy HH:mm");

    if (order.firstReadAt().isValid()) {
        info += "\nПрочитана: " + order.firstReadAt().toString("dd.MM.yyyy HH:mm");
    }
    if (!order.requestDetails().isEmpty()) {
        info += "\n\nТехническое задание:\n" + order.requestDetails();
    }
    if (!order.customerWishes().isEmpty()) {
        info += "\n\nПожелания клиента:\n" + order.customerWishes();
    }
    if (order.plannedStartDate().isValid()) {
        info += "\n\nНачало работы: " + order.plannedStartDate().toString("dd.MM.yyyy");
        if (order.plannedReadyFrom().isValid() && order.plannedReadyTo().isValid()) {
            info += "\nОжидаемая готовность: "
                + order.plannedReadyFrom().toString("dd.MM.yyyy")
                + " — " + order.plannedReadyTo().toString("dd.MM.yyyy");
        }
    }
    return info;
}

} 
