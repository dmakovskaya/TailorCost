#include "Order.h"
#include "Product.h"
#include "Service.h"

#include <utility>
#include <QTime>

Order::Order(QString customerName,
             std::shared_ptr<const Product> product,
             Material material,
             std::shared_ptr<const Service> service,
             double materialQuantityMeters)
    : m_customerName(std::move(customerName)),
      m_product(std::move(product)),
      m_material(std::move(material)),
      m_service(std::move(service)),
      m_materialQuantityMeters(materialQuantityMeters)
{
}

QString Order::customerName() const { return m_customerName; }
void Order::setCustomerPhone(const QString& phone) { m_customerPhone = phone; }
QString Order::customerPhone() const { return m_customerPhone; }
void Order::setCustomerWishes(const QString& wishes) { m_customerWishes = wishes; }
QString Order::customerWishes() const { return m_customerWishes; }
std::shared_ptr<const Product> Order::product() const { return m_product; }
Material Order::material() const { return m_material; }
std::shared_ptr<const Service> Order::service() const { return m_service; }
double Order::materialQuantityMeters() const { return m_materialQuantityMeters; }

void Order::setMaterialSource(MaterialSource source) { m_materialSource = source; }
MaterialSource Order::materialSource() const { return m_materialSource; }

void Order::addAdditionalOperation(const AdditionalOperation& operation)
{
    m_additionalOperations.push_back(operation);
}
const std::vector<AdditionalOperation>& Order::additionalOperations() const
{
    return m_additionalOperations;
}

void Order::setUrgency(Urgency urgency) { m_urgency = urgency; }
Urgency Order::urgency() const { return m_urgency; }

void Order::setComplexity(Complexity complexity)
{
    m_complexity = complexity;
    m_hasComplexity = true;
}
Complexity Order::complexity() const { return m_complexity; }
bool Order::hasComplexity() const { return m_hasComplexity; }

void Order::setPreliminaryPrice(qint64 priceKopecks) { m_preliminaryPriceKopecks = priceKopecks; }
qint64 Order::preliminaryPrice() const { return m_preliminaryPriceKopecks; }
void Order::setFinalPrice(qint64 priceKopecks) { m_finalPriceKopecks = priceKopecks; }
qint64 Order::finalPrice() const { return m_finalPriceKopecks; }
void Order::setCustomWorkPrice(qint64 priceKopecks) { m_customWorkPriceKopecks = priceKopecks; }
qint64 Order::customWorkPrice() const { return m_customWorkPriceKopecks; }

OrderStatus Order::status() const { return m_status; }
void Order::setStatus(OrderStatus status) { m_status = status; }

void Order::approveByMaster()
{
    if (m_status == OrderStatus::New || m_status == OrderStatus::UnderReview) {
        m_status = OrderStatus::AwaitingClientApproval;
        m_masterApprovedAt = QDateTime::currentDateTime();
    }
}

void Order::approveByClient()
{
    if (m_status == OrderStatus::AwaitingClientApproval) {
        m_status = OrderStatus::InProgress;
        m_clientApprovedAt = QDateTime::currentDateTime();
    }
}

void Order::rejectByMaster(const QString& reason)
{
    m_rejectionReason = reason;
    m_status = OrderStatus::RejectedByMaster;
}

void Order::rejectByClient()
{
    if (m_status == OrderStatus::AwaitingClientApproval)
        m_status = OrderStatus::RejectedByClient;
}

QString Order::rejectionReason() const { return m_rejectionReason; }
void Order::setRequestDetails(const QString& details) { m_requestDetails = details; }
QString Order::requestDetails() const { return m_requestDetails; }

QDateTime Order::createdAt() const { return m_createdAt; }
QDateTime Order::firstReadAt() const { return m_firstReadAt; }
QDateTime Order::masterApprovedAt() const { return m_masterApprovedAt; }
QDateTime Order::clientApprovedAt() const { return m_clientApprovedAt; }
QDateTime Order::workStartedAt() const { return m_workStartedAt; }
QDateTime Order::completedAt() const { return m_completedAt; }
QDate Order::plannedStartDate() const { return m_plannedStartDate; }
QDate Order::plannedReadyFrom() const { return m_plannedReadyFrom; }
QDate Order::plannedReadyTo() const { return m_plannedReadyTo; }

void Order::markRead()
{
    if (m_firstReadAt.isNull())
        m_firstReadAt = QDateTime::currentDateTime();
    if (m_status == OrderStatus::New)
        m_status = OrderStatus::UnderReview;
}

void Order::setPlannedStartDate(const QDate& date)
{
    m_plannedStartDate = date;
    if (!date.isValid()) {
        m_workStartedAt = QDateTime();
        m_plannedReadyFrom = QDate();
        m_plannedReadyTo = QDate();
        return;
    }

    m_workStartedAt = QDateTime(date, QTime(9, 0));
    int minDays = 5;
    int maxDays = 7;
    switch (m_urgency) {
    case Urgency::Ordinary: minDays = 5; maxDays = 7; break;
    case Urgency::Expedited: minDays = 2; maxDays = 4; break;
    case Urgency::Express: minDays = 1; maxDays = 1; break;
    }
    m_plannedReadyFrom = date.addDays(minDays);
    m_plannedReadyTo = date.addDays(maxDays);
}

void Order::markCompleted()
{
    m_completedAt = QDateTime::currentDateTime();
    m_status = OrderStatus::Completed;
}

void Order::restoreLifecycle(OrderStatus status,
                             const QDateTime& createdAt,
                             const QDateTime& firstReadAt,
                             const QDateTime& masterApprovedAt,
                             const QDateTime& clientApprovedAt,
                             const QDateTime& workStartedAt,
                             const QDateTime& completedAt,
                             const QDate& plannedStartDate,
                             const QDate& plannedReadyFrom,
                             const QDate& plannedReadyTo,
                             const QString& rejectionReason)
{
    m_status = status;
    m_createdAt = createdAt;
    m_firstReadAt = firstReadAt;
    m_masterApprovedAt = masterApprovedAt;
    m_clientApprovedAt = clientApprovedAt;
    m_workStartedAt = workStartedAt;
    m_completedAt = completedAt;
    m_plannedStartDate = plannedStartDate;
    m_plannedReadyFrom = plannedReadyFrom;
    m_plannedReadyTo = plannedReadyTo;
    m_rejectionReason = rejectionReason;
}
