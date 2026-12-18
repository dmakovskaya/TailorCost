
#pragma once

#include "Material.h"

#include <QString>
#include <QDate>
#include <QDateTime>
#include <memory>
#include <vector>

class Product;
class Service;

// Состояние заявки
enum class OrderStatus
{
    New,
    UnderReview,
    AwaitingClientApproval,
    InProgress,
    Completed,
    RejectedByMaster,
    RejectedByClient
};

// Сложность определяет мастер
enum class Complexity
{
    Simple,
    Medium,
    High
};

// Срочность выбирает клиент
enum class Urgency
{
    Ordinary,
    Expedited,
    Express
};

// Дополнительная операция
struct AdditionalOperation
{
    QString name;
    QString description;

    // Цена в копейках
    qint64 priceKopecks = 0;

    // Найдена ли операция в каталоге
    bool recognized = false;

    // Подтвердил ли мастер операцию
    bool approvedByMaster = false;
};

class Order
{
public:
    Order(QString customerName,
          std::shared_ptr<const Product> product,
          Material material,
          std::shared_ptr<const Service> service,
          double materialQuantityMeters);

    // Основные данные
    QString customerName() const;
    void setCustomerPhone(const QString& phone);
    QString customerPhone() const;
    void setCustomerWishes(const QString& wishes);
    QString customerWishes() const;
    std::shared_ptr<const Product> product() const;
    Material material() const;
    std::shared_ptr<const Service> service() const;
    double materialQuantityMeters() const;

    // Источник материала
    void setMaterialSource(MaterialSource source);
    MaterialSource materialSource() const;

    // Дополнительные операции
    void addAdditionalOperation(const AdditionalOperation& operation);
    const std::vector<AdditionalOperation>& additionalOperations() const;

    // Срочность
    void setUrgency(Urgency urgency);
    Urgency urgency() const;

    // Сложность
    void setComplexity(Complexity complexity);
    Complexity complexity() const;
    bool hasComplexity() const;

    // Стоимость в копейках
    void setPreliminaryPrice(qint64 priceKopecks);
    qint64 preliminaryPrice() const;

    void setFinalPrice(qint64 priceKopecks);
    qint64 finalPrice() const;
    void setCustomWorkPrice(qint64 priceKopecks);
    qint64 customWorkPrice() const;

    // Статус заявки
    OrderStatus status() const;
    void setStatus(OrderStatus status);

    // Согласование мастером и клиентом
    void approveByMaster();
    void approveByClient();

    // Отказы
    void rejectByMaster(const QString& reason);
    void rejectByClient();

    QString rejectionReason() const;

    void setRequestDetails(const QString& details);
    QString requestDetails() const;

    // Временные отметки жизненного цикла заказа
    QDateTime createdAt() const;
    QDateTime firstReadAt() const;
    QDateTime masterApprovedAt() const;
    QDateTime clientApprovedAt() const;
    QDateTime workStartedAt() const;
    QDateTime completedAt() const;
    QDate plannedStartDate() const;
    QDate plannedReadyFrom() const;
    QDate plannedReadyTo() const;
    void markRead();
    void setPlannedStartDate(const QDate& date);
    void markCompleted();
    void restoreLifecycle(OrderStatus status,
                          const QDateTime& createdAt,
                          const QDateTime& firstReadAt,
                          const QDateTime& masterApprovedAt,
                          const QDateTime& clientApprovedAt,
                          const QDateTime& workStartedAt,
                          const QDateTime& completedAt,
                          const QDate& plannedStartDate,
                          const QDate& plannedReadyFrom,
                          const QDate& plannedReadyTo,
                          const QString& rejectionReason);

private:
    QString m_customerName;
    QString m_customerPhone;
    QString m_customerWishes;
    std::shared_ptr<const Product> m_product;
    Material m_material;
    std::shared_ptr<const Service> m_service;
    double m_materialQuantityMeters = 0.0;

    MaterialSource m_materialSource = MaterialSource::Atelier;

    std::vector<AdditionalOperation> m_additionalOperations;

    Urgency m_urgency = Urgency::Ordinary;

    Complexity m_complexity = Complexity::Simple;
    bool m_hasComplexity = false;

    qint64 m_preliminaryPriceKopecks = 0;
    qint64 m_finalPriceKopecks = 0;
    qint64 m_customWorkPriceKopecks = 0;

    OrderStatus m_status = OrderStatus::New;
    QDateTime m_createdAt = QDateTime::currentDateTime();
    QDateTime m_firstReadAt;
    QDateTime m_masterApprovedAt;
    QDateTime m_clientApprovedAt;
    QDateTime m_workStartedAt;
    QDateTime m_completedAt;
    QDate m_plannedStartDate;
    QDate m_plannedReadyFrom;
    QDate m_plannedReadyTo;
    QString m_rejectionReason;
    QString m_requestDetails;
};
