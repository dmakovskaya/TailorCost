#include "MainWindow.h"
#include "MainWindowHelpers.h"
#include "../pricing/PriceCalculator.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QLabel>
#include <QColor>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QListWidget>
#include <QInputDialog>
#include <QStackedWidget>
#include <QListWidgetItem>
#include <QDate>
#include <cmath>
#include <QScrollArea>
#include <QFormLayout>

using namespace MainWindowHelpers;

QWidget *MainWindow::buildMasterTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(16);

    auto *title = new QLabel("Рабочее место мастера");
    title->setObjectName("appTitle");
    layout->addWidget(title);
    auto *subtitle = new QLabel("Входящие заявки клиентов. Нажмите на имя, чтобы открыть полную заявку и принять решение.");
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    m_masterStack = new QStackedWidget(page);
    layout->addWidget(m_masterStack, 1);

    // Экран 1: только список клиентов и статусы.
    m_masterListPage = new QWidget;
    auto *listLayout = new QVBoxLayout(m_masterListPage);
    listLayout->setContentsMargins(0, 0, 0, 0);
    auto *listCard = makeCard("Входящие заявки", listLayout);
    m_masterOrdersList = new QListWidget;
    m_masterOrdersList->setMinimumHeight(300);
    m_masterOrdersList->setSpacing(7);
    m_masterOrdersList->setStyleSheet(
        "QListWidget { background:#101a2b; border:1px solid #344763; border-radius:10px; padding:8px; }"
        "QListWidget::item { padding:13px 12px; margin:3px; border-radius:7px; background:#1b2940; }"
        "QListWidget::item:selected { background:#284b70; color:#ffffff; }");
    qobject_cast<QVBoxLayout *>(listCard->layout())->addWidget(m_masterOrdersList);
    connect(m_masterOrdersList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item) selectMasterOrder(m_masterOrdersList->row(item));
    });
    m_masterStack->addWidget(m_masterListPage);

    // Экран 2: полная заявка и все действия мастера в одном окне.
    m_masterDetailPage = new QWidget;
    auto *detailPageLayout = new QVBoxLayout(m_masterDetailPage);
    detailPageLayout->setContentsMargins(0, 0, 0, 0);
    auto *backButton = new QPushButton("← Назад к входящим заявкам");
    backButton->setObjectName("secondary");
    detailPageLayout->addWidget(backButton, 0, Qt::AlignLeft);
    connect(backButton, &QPushButton::clicked, this, [this]() {
        if (m_masterStack && m_masterListPage) m_masterStack->setCurrentWidget(m_masterListPage);
    });

    // Прокручиваемая область: на небольших окнах блок оценки не наезжает
    // на сведения о клиенте, а остаётся ниже них.
    auto *detailScroll = new QScrollArea(m_masterDetailPage);
    detailScroll->setWidgetResizable(true);
    detailScroll->setFrameShape(QFrame::NoFrame);
    detailScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *detailContent = new QWidget;
    auto *detailContentLayout = new QVBoxLayout(detailContent);
    detailContentLayout->setContentsMargins(0, 0, 0, 0);
    detailContentLayout->setSpacing(12);

    auto *detailsCard = makeCard("Данные выбранного заказа", detailContentLayout);
    auto *details = qobject_cast<QVBoxLayout *>(detailsCard->layout());
    m_masterOrderDetails = new QLabel("Выберите клиента во входящих заявках.");
    m_masterOrderDetails->setWordWrap(true);
    m_masterOrderDetails->setMinimumHeight(175);
    m_masterOrderDetails->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_masterOrderDetails->setStyleSheet(
        "QLabel { background:#101a2b; border:1px solid #344763; border-radius:9px;"
        " padding:14px; color:#e8edf7; line-height:1.4; }");
    details->addWidget(m_masterOrderDetails);

    auto *assessment = new QFormLayout;
    assessment->setVerticalSpacing(12);
    m_complexityCombo = new QComboBox;
    m_complexityCombo->addItem("Простая — ×1,0", static_cast<int>(Complexity::Simple));
    m_complexityCombo->addItem("Средняя — ×1,2", static_cast<int>(Complexity::Medium));
    m_complexityCombo->addItem("Высокая — ×1,5", static_cast<int>(Complexity::High));
    m_customWorkSpin = new QDoubleSpinBox;
    m_customWorkSpin->setRange(0.0, 1000000.0);
    m_customWorkSpin->setDecimals(2);
    m_customWorkSpin->setSuffix(" ₽");
    m_customWorkSpin->setKeyboardTracking(true);
    assessment->addRow("Сложность", m_complexityCombo);
    assessment->addRow("Нестандартные работы", m_customWorkSpin);
    m_startDateEdit = new QDateEdit(QDate::currentDate());
    m_startDateEdit->setCalendarPopup(true);
    m_startDateEdit->setDisplayFormat("dd.MM.yyyy");
    m_startDateEdit->setMinimumDate(QDate::currentDate());
    m_startDateEdit->setEnabled(false);
    assessment->addRow("Дата начала работы", m_startDateEdit);
    details->addLayout(assessment);

    connect(m_startDateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        if (m_selectedMasterOrder < 0 || m_selectedMasterOrder >= static_cast<int>(m_orders.size())) return;
        auto &order = *m_orders[static_cast<size_t>(m_selectedMasterOrder)];
        if (order.status() == OrderStatus::InProgress) {
            order.setPlannedStartDate(date);
            refreshOrderLists();
        }
    });

    auto updateMasterPreview = [this]() {
        if (m_selectedMasterOrder < 0 || m_selectedMasterOrder >= static_cast<int>(m_orders.size()) || !m_masterFinalPrice) return;
        auto &order = *m_orders[static_cast<size_t>(m_selectedMasterOrder)];
        order.setComplexity(static_cast<Complexity>(m_complexityCombo->currentData().toInt()));
        const qint64 custom = static_cast<qint64>(std::llround(m_customWorkSpin->value() * 100.0));
        const auto preview = PriceCalculator::calculateFinal(order, custom);
        if (preview.isValid())
            m_masterFinalPrice->setText("Предварительная цена: " + money(order.preliminaryPrice())
                + "\nПосле оценки мастера: " + money(preview.totalKopecks));
    };
    connect(m_complexityCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [updateMasterPreview](int){ updateMasterPreview(); });
    connect(m_customWorkSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [updateMasterPreview](double){ updateMasterPreview(); });

    m_masterFinalPrice = new QLabel("Итоговая стоимость: —");
    m_masterFinalPrice->setObjectName("price");
    m_masterFinalPrice->setWordWrap(true);
    details->addWidget(m_masterFinalPrice);

    auto *actions = new QHBoxLayout;
    auto *approveButton = new QPushButton("Утвердить цену");
    auto *rejectButton = new QPushButton("Отклонить заявку");
    rejectButton->setObjectName("secondary");
    auto *completeButton = new QPushButton("Отметить выполненным");
    completeButton->setObjectName("secondary");
    actions->addWidget(approveButton);
    actions->addWidget(rejectButton);
    actions->addWidget(completeButton);
    actions->addStretch();
    details->addLayout(actions);

    detailScroll->setWidget(detailContent);
    detailPageLayout->addWidget(detailScroll, 1);

    connect(approveButton, &QPushButton::clicked, this, &MainWindow::approveMasterOrder);
    connect(rejectButton, &QPushButton::clicked, this, &MainWindow::rejectMasterOrder);
    connect(completeButton, &QPushButton::clicked, this, [this]() {
        if (m_selectedMasterOrder < 0 || m_selectedMasterOrder >= static_cast<int>(m_orders.size())) return;
        auto &order = *m_orders[static_cast<size_t>(m_selectedMasterOrder)];
        if (order.status() != OrderStatus::InProgress) {
            QMessageBox::information(this, "Недоступно", "Завершить можно только заказ, который находится в работе.");
            return;
        }
        order.markCompleted();
        refreshOrderLists();
        QMessageBox::information(this, "Заказ завершён", "Дата и время завершения сохранены.");
    });

    m_masterStack->addWidget(m_masterDetailPage);
    m_masterStack->setCurrentWidget(m_masterListPage);
    refreshOrderLists();
    return page;
}

QString MainWindow::statusText(OrderStatus status) const
{
    switch (status) {
    case OrderStatus::New: return "Не прочитано";
    case OrderStatus::UnderReview: return "Прочитано — цена не утверждена";
    case OrderStatus::AwaitingClientApproval: return "Утверждено — ожидает ответа клиента";
    case OrderStatus::InProgress: return "В работе";
    case OrderStatus::Completed: return "Завершена";
    case OrderStatus::RejectedByMaster: return "Отклонена мастером";
    case OrderStatus::RejectedByClient: return "Отклонена клиентом";
    }
    return "Неизвестно";
}

void MainWindow::refreshOrderLists()
{
    if (m_masterOrdersList) {
        const int selected = m_selectedMasterOrder;
        m_masterOrdersList->blockSignals(true);
        m_masterOrdersList->clear();
        for (size_t i = 0; i < m_orders.size(); ++i) {
            const auto &o = m_orders[i];
            auto *entry = new QListWidgetItem(QString("%1     •     %2")
                .arg(o->customerName(), statusText(o->status())));
            entry->setToolTip(QString("Заявка №%1. Нажмите, чтобы открыть подробности.").arg(static_cast<qulonglong>(i + 1)));
            switch (o->status()) {
            case OrderStatus::New: entry->setForeground(QColor("#f0b35a")); break;
            case OrderStatus::UnderReview: entry->setForeground(QColor("#62d7f5")); break;
            case OrderStatus::AwaitingClientApproval: entry->setForeground(QColor("#b69cff")); break;
            case OrderStatus::InProgress: entry->setForeground(QColor("#65d69a")); break;
            case OrderStatus::Completed: entry->setForeground(QColor("#9eacc4")); break;
            case OrderStatus::RejectedByMaster:
            case OrderStatus::RejectedByClient: entry->setForeground(QColor("#ff7b83")); break;
            }
            m_masterOrdersList->addItem(entry);
        }
        if (selected >= 0 && selected < static_cast<int>(m_orders.size()))
            m_masterOrdersList->setCurrentRow(selected);
        m_masterOrdersList->blockSignals(false);
        if (m_orders.empty()) {
            m_selectedMasterOrder = -1;
            if (m_masterStack && m_masterListPage) m_masterStack->setCurrentWidget(m_masterListPage);
        }
    }

    if (m_clientOrdersList) {
        const int selected = m_clientOrdersList->currentRow();
        m_clientOrdersList->clear();
        for (size_t i = 0; i < m_orders.size(); ++i)
            m_clientOrdersList->addItem(QString("#%1 — %2").arg(static_cast<qulonglong>(i + 1)).arg(statusText(m_orders[i]->status())));
        if (!m_orders.empty())
            m_clientOrdersList->setCurrentRow(qBound(0, selected, static_cast<int>(m_orders.size()) - 1));
        else if (m_clientOrderDetails)
            m_clientOrderDetails->setText("Заявок пока нет.");
    }

    if (m_selectedMasterOrder >= 0 &&
        m_selectedMasterOrder < static_cast<int>(m_orders.size())) {
        const auto &o = m_orders[static_cast<size_t>(m_selectedMasterOrder)];

        const QString info = masterOrderDetailsText(*o);

        if (m_masterOrderDetails) {
            m_masterOrderDetails->setText(info);
        }

        if (m_startDateEdit) {
            m_startDateEdit->setEnabled(o->status() == OrderStatus::InProgress);
        }

        if (m_masterFinalPrice) {
            if (o->finalPrice() > 0) {
                m_masterFinalPrice->setText(
                    "Предварительно: " + money(o->preliminaryPrice())
                    + "\nУтверждённая стоимость: " + money(o->finalPrice()));
            } else {
                m_masterFinalPrice->setText(
                    "Предварительно: " + money(o->preliminaryPrice())
                    + "\nВыберите сложность — сумма пересчитается автоматически.");
            }
        }
    }

    if (m_selectedClientOrder >= 0 && m_selectedClientOrder < static_cast<int>(m_orders.size())) {
        const auto &o = m_orders[static_cast<size_t>(m_selectedClientOrder)];
        QString info = "Статус: " + statusText(o->status())
            + "\nЗаявка создана: " + o->createdAt().toString("dd.MM.yyyy HH:mm");
        if (o->firstReadAt().isValid()) info += "\nЗаявка прочитана мастером: " + o->firstReadAt().toString("dd.MM.yyyy HH:mm");
        if (o->masterApprovedAt().isValid()) info += "\nЦена утверждена мастером: " + o->masterApprovedAt().toString("dd.MM.yyyy HH:mm");
        if (o->clientApprovedAt().isValid()) info += "\nЦена принята клиентом: " + o->clientApprovedAt().toString("dd.MM.yyyy HH:mm");
        if (o->completedAt().isValid()) info += "\nЗаказ завершён: " + o->completedAt().toString("dd.MM.yyyy HH:mm");
        if (o->plannedStartDate().isValid()) info += "\nНачало работы: " + o->plannedStartDate().toString("dd.MM.yyyy")
            + "\nОжидаемая готовность: " + o->plannedReadyFrom().toString("dd.MM.yyyy") + " — " + o->plannedReadyTo().toString("dd.MM.yyyy");
        if (o->finalPrice() > 0) info += "\nИтоговая цена: " + money(o->finalPrice());
        if (!o->rejectionReason().isEmpty()) info += "\nПричина отказа: " + o->rejectionReason();
        m_clientOrderDetails->setText(info);
    }

    saveOrders();
}

void MainWindow::selectMasterOrder(int row)
{
    if (row < 0 || row >= static_cast<int>(m_orders.size())) return;
    m_selectedMasterOrder = row;
    auto &order = *m_orders[static_cast<size_t>(row)];
    order.markRead();

    m_complexityCombo->setCurrentIndex(m_complexityCombo->findData(static_cast<int>(order.complexity())));
    order.setComplexity(static_cast<Complexity>(m_complexityCombo->currentData().toInt()));
    m_customWorkSpin->setValue(static_cast<double>(order.customWorkPrice()) / 100.0);
    if (m_startDateEdit) {
        m_startDateEdit->setEnabled(order.status() == OrderStatus::InProgress);
        m_startDateEdit->blockSignals(true);
        m_startDateEdit->setDate(order.plannedStartDate().isValid() ? order.plannedStartDate() : QDate::currentDate());
        m_startDateEdit->blockSignals(false);
    }

    const QString info = masterOrderDetailsText(order);

    if (m_masterOrderDetails) {
        m_masterOrderDetails->setText(info);
    }
    const qint64 customWorkKopecks = static_cast<qint64>(
        std::llround(m_customWorkSpin->value() * 100.0));
    const auto preview = PriceCalculator::calculateFinal(order, customWorkKopecks);
    m_masterFinalPrice->setText(
        "Предварительная цена: " + money(order.preliminaryPrice())
        + (preview.isValid()
            ? "\nПосле оценки мастера: " + money(preview.totalKopecks)
            : QString()));
    if (m_masterStack && m_masterDetailPage) m_masterStack->setCurrentWidget(m_masterDetailPage);
    refreshOrderLists();
}

void MainWindow::approveMasterOrder()
{
    if (m_selectedMasterOrder < 0 || m_selectedMasterOrder >= static_cast<int>(m_orders.size())) {
        QMessageBox::warning(this, "Нет заказа", "Сначала выберите заявку.");
        return;
    }
    auto &o = *m_orders[static_cast<size_t>(m_selectedMasterOrder)];
    if (o.status() == OrderStatus::RejectedByMaster || o.status() == OrderStatus::RejectedByClient) {
        QMessageBox::warning(this, "Заявка закрыта", "Отклонённую заявку нельзя утвердить.");
        return;
    }
    o.setComplexity(static_cast<Complexity>(m_complexityCombo->currentData().toInt()));
    const qint64 custom = static_cast<qint64>(std::llround(m_customWorkSpin->value() * 100.0));
    const auto price = PriceCalculator::calculateFinal(o, custom);
    if (!price.isValid()) {
        QMessageBox::warning(this, "Ошибка расчёта", price.error);
        return;
    }
    o.setFinalPrice(price.totalKopecks);
    o.setCustomWorkPrice(custom);
    o.approveByMaster();
    refreshOrderLists();
    QMessageBox::information(this, "Цена утверждена",
        "Клиент может принять или отклонить итоговую стоимость: " + money(price.totalKopecks));
}

void MainWindow::rejectMasterOrder()
{
    if (m_selectedMasterOrder < 0 || m_selectedMasterOrder >= static_cast<int>(m_orders.size())) {
        QMessageBox::warning(this, "Нет заказа", "Сначала выберите заявку.");
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, "Отклонить заявку",
        "Причина отказа:", QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || reason.isEmpty()) return;
    m_orders[static_cast<size_t>(m_selectedMasterOrder)]->rejectByMaster(reason);
    refreshOrderLists();
}

void MainWindow::approveClientOrder()
{
    if (m_selectedClientOrder < 0 || m_selectedClientOrder >= static_cast<int>(m_orders.size())) {
        QMessageBox::warning(this, "Нет заявки", "Выберите заявку.");
        return;
    }
    auto &o = *m_orders[static_cast<size_t>(m_selectedClientOrder)];
    if (o.status() != OrderStatus::AwaitingClientApproval) {
        QMessageBox::information(this, "Пока недоступно", "Заявка ещё не ожидает согласования цены.");
        return;
    }
    o.approveByClient();
    refreshOrderLists();
    QMessageBox::information(this, "Цена принята", "Мастер сможет назначить дату начала работы.");
}

void MainWindow::rejectClientOrder()
{
    if (m_selectedClientOrder < 0 || m_selectedClientOrder >= static_cast<int>(m_orders.size())) {
        QMessageBox::warning(this, "Пока недоступно", "Выберите заявку, ожидающую согласования цены.");
        return;
    }
    auto &o = *m_orders[static_cast<size_t>(m_selectedClientOrder)];
    if (o.status() != OrderStatus::AwaitingClientApproval) {
        QMessageBox::information(this, "Пока недоступно", "Заявка ещё не ожидает согласования цены.");
        return;
    }
    o.rejectByClient();
    refreshOrderLists();
}
