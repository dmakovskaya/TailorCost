#include "MainWindow.h"
#include "MainWindowHelpers.h"
#include "../catalog/Catalog.h"
#include "../models/Service.h"
#include "../pricing/PriceCalculator.h"
#include "../pricing/FabricEstimator.h"

#include <QComboBox>
#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QListWidget>
#include <QScrollArea>
#include <QListWidgetItem>
#include <QStringList>
#include <cmath>
#include <memory>

using namespace MainWindowHelpers;

QWidget *MainWindow::buildClientTab()
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(16);

    auto *title = new QLabel("Оформление заказа");
    title->setObjectName("appTitle");
    root->addWidget(title);
    auto *subtitle = new QLabel("Заполните параметры изделия. Поля меняются в зависимости от выбранной услуги и автоматически рассчитывают ориентировочный расход ткани.");
    subtitle->setObjectName("subtitle"); subtitle->setWordWrap(true); root->addWidget(subtitle);

    auto *customerCard = makeCard("Контактные данные", root);
    auto *customerLayout = qobject_cast<QVBoxLayout *>(customerCard->layout());
    m_customerNameEdit = new QLineEdit;
    m_customerNameEdit->setPlaceholderText("Например, Анна");
    customerLayout->addWidget(new QLabel("Имя клиента"));
    customerLayout->addWidget(m_customerNameEdit);
    m_customerPhoneEdit = new QLineEdit;
    m_customerPhoneEdit->setPlaceholderText("+7 (___) ___-__-__");
    m_customerPhoneEdit->setInputMask("+7 (999) 000-00-00;_");
    customerLayout->addWidget(new QLabel("Номер телефона"));
    customerLayout->addWidget(m_customerPhoneEdit);

    auto *serviceCard = makeCard("Параметры заказа", root);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setHorizontalSpacing(18); form->setVerticalSpacing(12);
    m_serviceCombo = new QComboBox;
    m_serviceCombo->addItem("Пошив", "sewing"); m_serviceCombo->addItem("Ремонт", "repair");
    m_productCombo = new QComboBox;
    for (const auto &product : m_catalog->products()) m_productCombo->addItem(product->name(), product->id());
    m_materialCombo = new QComboBox;
    for (const auto &material : m_catalog->materials()) m_materialCombo->addItem(material.name, material.id);
    m_quantitySpin = new QDoubleSpinBox;
    m_quantitySpin->setRange(0.0, 100.0); m_quantitySpin->setDecimals(2); m_quantitySpin->setSingleStep(0.1); m_quantitySpin->setSuffix(" м"); m_quantitySpin->setValue(0.0);
    // Расход ткани рассчитывается программой, отдельного поля ручного ввода нет.
    m_quantitySpin->hide();
    m_materialSourceCombo = new QComboBox;
    m_materialSourceCombo->addItem("Материал ателье (включить в цену)", static_cast<int>(MaterialSource::Atelier));
    m_materialSourceCombo->addItem("Свой материал (не включать в цену)", static_cast<int>(MaterialSource::Customer));
    m_urgencyCombo = new QComboBox;
    m_urgencyCombo->addItem("Обычный срок — 5–7 дней", static_cast<int>(Urgency::Ordinary));
    m_urgencyCombo->addItem("Срочно — 2–4 дня (+30%)", static_cast<int>(Urgency::Expedited));
    m_urgencyCombo->addItem("Экспресс — 1 день (+60%)", static_cast<int>(Urgency::Express));
    form->addRow("Тип услуги", m_serviceCombo);
    form->addRow("Изделие", m_productCombo);
    form->addRow("Материал", m_materialCombo);
    form->addRow("Источник материала / фурнитуры", m_materialSourceCombo);
    form->addRow("Срочность", m_urgencyCombo);
    qobject_cast<QVBoxLayout *>(serviceCard->layout())->addLayout(form);

    m_sewingPanel = new QWidget;
    auto *sewLayout = new QVBoxLayout(m_sewingPanel); sewLayout->setContentsMargins(0,0,0,0); sewLayout->setSpacing(10);
    auto *measureCard = makeCard("Мерки клиента", sewLayout);
    auto *measureForm = new QFormLayout; measureForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); measureForm->setVerticalSpacing(9);
    const QStringList keys = {"Обхват груди, см", "Обхват талии, см", "Обхват бёдер, см", "Длина изделия, см", "Длина рукава, см", "Обхват шеи, см", "Ширина плеч, см", "Длина шага, см"};
    for (const QString &key : keys) {
        auto *spin = new QDoubleSpinBox;
        spin->setRange(0, 250);
        spin->setDecimals(1);
        spin->setSingleStep(0.5);
        spin->setSuffix(" см");
        spin->setSpecialValueText("Введите мерку");
        spin->setKeyboardTracking(true);
        spin->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        spin->setAlignment(Qt::AlignLeft);
        spin->setReadOnly(false);
        spin->setEnabled(true);
        spin->setFocusPolicy(Qt::StrongFocus);
        m_measurementInputs[key] = spin; measureForm->addRow(key, spin);
        connect(spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ updateEstimate(); });
    }
    qobject_cast<QVBoxLayout *>(measureCard->layout())->addLayout(measureForm);


    m_fabricWidthSpin = new QDoubleSpinBox;
    m_fabricWidthSpin->setRange(60, 300);
    m_fabricWidthSpin->setValue(150);
    m_fabricWidthSpin->setSuffix(" см");
    m_fabricWidthSpin->hide();
    m_customerFabricLengthSpin = new QDoubleSpinBox;
    m_customerFabricLengthSpin->setRange(0, 100);
    m_customerFabricLengthSpin->setDecimals(2);
    m_customerFabricLengthSpin->setSuffix(" м");
    m_customerFabricLengthSpin->hide();
    measureForm->addRow("Ширина своей ткани", m_fabricWidthSpin);
    measureForm->addRow("Доступная длина своей ткани", m_customerFabricLengthSpin);
    m_fabricEstimateLabel = new QLabel("Введите мерки — здесь появится автоматический расчёт расхода ткани.");
    m_fabricEstimateLabel->setObjectName("muted");
    m_fabricEstimateLabel->setWordWrap(true);
    qobject_cast<QVBoxLayout *>(measureCard->layout())->addWidget(m_fabricEstimateLabel);
    auto updateMeasurementVisibility = [this, measureForm]() {
        const QString id = m_productCombo->currentData().toString();
        QStringList visible;
        if (id == "dress") visible = {"Обхват груди, см", "Обхват талии, см", "Обхват бёдер, см", "Длина изделия, см", "Длина рукава, см"};
        else if (id == "trousers") visible = {"Обхват талии, см", "Обхват бёдер, см", "Длина изделия, см", "Длина шага, см"};
        else if (id == "skirt") visible = {"Обхват талии, см", "Обхват бёдер, см", "Длина изделия, см"};
        else if (id == "shirt") visible = {"Обхват груди, см", "Обхват шеи, см", "Ширина плеч, см", "Длина изделия, см", "Длина рукава, см"};
        else visible = {"Обхват груди, см", "Обхват талии, см", "Обхват бёдер, см", "Ширина плеч, см", "Длина изделия, см", "Длина рукава, см"};
        for (const auto &entry : m_measurementInputs) {
            const bool show = visible.contains(entry.first);
            entry.second->setVisible(show);
            if (auto *label = measureForm->labelForField(entry.second)) label->setVisible(show);
        }

        const bool ownFabric = m_materialSourceCombo
            && m_materialSourceCombo->currentData().toInt()
                == static_cast<int>(MaterialSource::Customer);
        m_fabricWidthSpin->setVisible(ownFabric);
        m_customerFabricLengthSpin->setVisible(ownFabric);
        if (auto *label = measureForm->labelForField(m_fabricWidthSpin))
            label->setVisible(ownFabric);
        if (auto *label = measureForm->labelForField(m_customerFabricLengthSpin))
            label->setVisible(ownFabric);
    };
    updateMeasurementVisibility();


    auto *extrasCard = makeCard("Дополнительные услуги", sewLayout);
    m_extraServicesList = new QListWidget; m_extraServicesList->setMaximumHeight(150);
    const QStringList extraServices = {"Подгонка по фигуре — 1 200 ₽", "Обработка края — 350 ₽", "Дополнительная отделка — 500 ₽", "Пришить подкладку — 900 ₽", "Декоративные элементы — от 400 ₽"};
    for (const QString &item : extraServices) { auto *it = new QListWidgetItem(item, m_extraServicesList); it->setFlags(it->flags() | Qt::ItemIsUserCheckable); it->setCheckState(Qt::Unchecked); }
    qobject_cast<QVBoxLayout *>(extrasCard->layout())->addWidget(m_extraServicesList);

    m_repairPanel = new QWidget;
    auto *repairLayout = new QVBoxLayout(m_repairPanel); repairLayout->setContentsMargins(0,0,0,0);
    auto *repairCard = makeCard("Операции ремонта", repairLayout);
    m_repairOperationsList = new QListWidget; m_repairOperationsList->setMaximumHeight(180);
    const QStringList repairOps = {"Укоротить брюки — 500 ₽", "Укоротить юбку — 500 ₽", "Укоротить рукава — 600 ₽", "Заменить молнию — 800 ₽", "Ремонт шва — 300 ₽", "Подгонка по фигуре — 1 200 ₽"};
    const QList<qint64> repairPrices = {50000,50000,60000,80000,30000,120000};
    for (int i=0;i<repairOps.size();++i) { auto *it = new QListWidgetItem(repairOps[i], m_repairOperationsList); it->setFlags(it->flags() | Qt::ItemIsUserCheckable); it->setCheckState(Qt::Unchecked); it->setData(Qt::UserRole, repairPrices[i]); }
    qobject_cast<QVBoxLayout *>(repairCard->layout())->addWidget(m_repairOperationsList);
    auto *hardwareCard = makeCard("Фурнитура для ремонта", repairLayout);
    m_hardwareList = new QListWidget; m_hardwareList->setMaximumHeight(145);
    const QStringList hardware = {"Молния — 250 ₽", "Пуговицы (комплект) — 150 ₽", "Крючки — 100 ₽", "Кнопки — 180 ₽", "Резинка — 120 ₽"};
    const QList<qint64> hardwarePrices = {25000,15000,10000,18000,12000};
    for (int i=0;i<hardware.size();++i) { auto *it = new QListWidgetItem(hardware[i], m_hardwareList); it->setFlags(it->flags() | Qt::ItemIsUserCheckable); it->setCheckState(Qt::Unchecked); it->setData(Qt::UserRole, hardwarePrices[i]); }
    qobject_cast<QVBoxLayout *>(hardwareCard->layout())->addWidget(m_hardwareList);

    root->addWidget(m_sewingPanel); root->addWidget(m_repairPanel);

    auto *wishesCard = makeCard("Дополнительные пожелания", root);
    m_customerWishesEdit = new QPlainTextEdit;
    m_customerWishesEdit->setPlaceholderText("Опишите желаемый фасон, особенности изделия, пожелания по посадке или работу, которой нет в списке дополнительных услуг...");
    m_customerWishesEdit->setMinimumHeight(100);
    m_customerWishesEdit->setTabChangesFocus(false);
    qobject_cast<QVBoxLayout *>(wishesCard->layout())->addWidget(m_customerWishesEdit);

    auto *priceCard = makeCard("Предварительная стоимость", root);
    auto *priceLayout = qobject_cast<QVBoxLayout *>(priceCard->layout());
    m_priceLabel = new QLabel("— ₽"); m_priceLabel->setObjectName("price"); priceLayout->addWidget(m_priceLabel);
    m_priceDetailsLabel = new QLabel("Стоимость появится после заполнения параметров."); m_priceDetailsLabel->setObjectName("muted"); m_priceDetailsLabel->setWordWrap(true); priceLayout->addWidget(m_priceDetailsLabel);
    auto *sendButton = new QPushButton("Отправить заявку"); priceLayout->addWidget(sendButton);
    auto *clearButton = new QPushButton("Очистить форму"); clearButton->setObjectName("secondary"); priceLayout->addWidget(clearButton);

    auto *ordersCard = makeCard("Мои заявки и согласование цены", root);
    auto *ordersLayout = qobject_cast<QVBoxLayout *>(ordersCard->layout());
    m_clientOrdersList = new QListWidget; m_clientOrdersList->setMaximumHeight(130); ordersLayout->addWidget(m_clientOrdersList);
    m_clientOrderDetails = new QLabel("Выберите заявку, чтобы увидеть её статус и итоговую цену."); m_clientOrderDetails->setObjectName("muted"); m_clientOrderDetails->setWordWrap(true); ordersLayout->addWidget(m_clientOrderDetails);
    auto *clientActions = new QHBoxLayout; auto *acceptButton = new QPushButton("Принять итоговую цену"); auto *declineButton = new QPushButton("Отклонить цену"); declineButton->setObjectName("secondary"); clientActions->addWidget(acceptButton); clientActions->addWidget(declineButton); clientActions->addStretch(); ordersLayout->addLayout(clientActions);

    auto recalc = [this]() { updateEstimate(); };
    connect(m_serviceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){ const bool sewing=m_serviceCombo->currentData().toString()=="sewing"; m_sewingPanel->setVisible(sewing); m_repairPanel->setVisible(!sewing); updateEstimate(); });
    connect(m_productCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [updateMeasurementVisibility, this](int){ updateMeasurementVisibility(); updateEstimate(); });
    connect(m_materialCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, recalc);
    connect(m_quantitySpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, recalc);
    connect(m_materialSourceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this, updateMeasurementVisibility](int) {
                updateMeasurementVisibility();
                updateEstimate();
            });
    connect(m_urgencyCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, recalc);
    connect(m_fabricWidthSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, recalc);
    connect(m_customerFabricLengthSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, recalc);
    auto listRecalc=[this](QListWidgetItem*){ updateEstimate(); };
    connect(m_repairOperationsList, &QListWidget::itemChanged, this, listRecalc);
    connect(m_extraServicesList, &QListWidget::itemChanged, this, listRecalc);
    connect(m_hardwareList, &QListWidget::itemChanged, this, listRecalc);
    connect(sendButton, &QPushButton::clicked, this, &MainWindow::submitOrder);
    connect(clearButton, &QPushButton::clicked, this, [this]() {
        m_customerNameEdit->clear();
        m_customerPhoneEdit->clear();
        m_customerWishesEdit->clear();

        for (auto &entry : m_measurementInputs) {
            entry.second->setValue(0.0);
        }

        m_customerFabricLengthSpin->setValue(0.0);
        m_fabricWidthSpin->setValue(150.0);

        const auto clearCheckedItems = [](QListWidget *list) {
            for (int index = 0; index < list->count(); ++index) {
                list->item(index)->setCheckState(Qt::Unchecked);
            }
        };

        clearCheckedItems(m_extraServicesList);
        clearCheckedItems(m_repairOperationsList);
        clearCheckedItems(m_hardwareList);
        updateEstimate();
    });

    connect(m_clientOrdersList, &QListWidget::currentRowChanged, this, [this](int row) {
        m_selectedClientOrder = row;
        if (row < 0 || row >= static_cast<int>(m_orders.size())) {
            m_clientOrderDetails->setText(
                "Выберите заявку, чтобы увидеть её статус и итоговую цену.");
            return;
        }

        const auto &order = m_orders[static_cast<size_t>(row)];
        QString info = "Статус: " + statusText(order->status())
            + "\nЗаявка создана: "
            + order->createdAt().toString("dd.MM.yyyy HH:mm");

        if (order->masterApprovedAt().isValid()) {
            info += "\nЦена утверждена мастером: "
                + order->masterApprovedAt().toString("dd.MM.yyyy HH:mm");
        }
        if (order->clientApprovedAt().isValid()) {
            info += "\nЦена принята клиентом: "
                + order->clientApprovedAt().toString("dd.MM.yyyy HH:mm");
        }
        if (order->plannedStartDate().isValid()) {
            info += "\nНачало работы: "
                + order->plannedStartDate().toString("dd.MM.yyyy")
                + "\nОжидаемая готовность: "
                + order->plannedReadyFrom().toString("dd.MM.yyyy")
                + " — " + order->plannedReadyTo().toString("dd.MM.yyyy");
        }
        if (order->finalPrice() > 0) {
            info += "\nИтоговая цена: " + money(order->finalPrice());
        }
        if (!order->rejectionReason().isEmpty()) {
            info += "\nПричина отказа: " + order->rejectionReason();
        }

        m_clientOrderDetails->setText(info);
    });

    connect(acceptButton, &QPushButton::clicked,
            this, &MainWindow::approveClientOrder);
    connect(declineButton, &QPushButton::clicked,
            this, &MainWindow::rejectClientOrder);
    m_sewingPanel->setVisible(true);
    m_customerFabricLengthSpin->setVisible(false);
    m_fabricWidthSpin->setVisible(false);
    if (auto *l = measureForm->labelForField(m_customerFabricLengthSpin)) l->setVisible(false);
    if (auto *l = measureForm->labelForField(m_fabricWidthSpin)) l->setVisible(false);
    m_repairPanel->setVisible(false);
    scroll->setWidget(page); updateEstimate(); return scroll;
}

void MainWindow::updateEstimate()
{
    if (!m_catalog || !m_priceLabel || !m_serviceCombo) return;
    const bool sewing = m_serviceCombo->currentData().toString() == "sewing";
    const int pi = m_productCombo->currentIndex(), mi = m_materialCombo->currentIndex();
    if (pi < 0 || mi < 0) return;

    const auto product = m_catalog->products().at(static_cast<size_t>(pi));
    const Material material = m_catalog->materials().at(static_cast<size_t>(mi));
    const bool atelier = m_materialSourceCombo->currentData().toInt() == static_cast<int>(MaterialSource::Atelier);
    double estimatedMeters = 0.0;
    QStringList measureText;
    for (const auto &entry : m_measurementInputs) {
        if (!entry.second->isHidden() && entry.second->value() > 0.0)
            measureText << entry.first + ": " + QString::number(entry.second->value(), 'f', 1) + " см";
    }

    if (sewing) {
        // Для ткани ателье используется базовая ширина 150 см
        // Для собственной ткани учитываются введённые ширина и доступная длина
        const QString id = product->id();
        const auto value = [this](const QString &key) {
            return m_measurementInputs.count(key)
                ? m_measurementInputs.at(key)->value() : 0.0;
        };
        const double fabricWidth = atelier ? 150.0 : m_fabricWidthSpin->value();
        estimatedMeters = FabricEstimator::estimateMeters(
            id,
            value("Длина изделия, см"),
            value("Длина рукава, см"),
            value("Обхват груди, см"),
            value("Обхват бёдер, см"),
            value("Обхват талии, см"),
            fabricWidth);

        m_quantitySpin->blockSignals(true);
        m_quantitySpin->setValue(estimatedMeters);
        m_quantitySpin->blockSignals(false);

        if (m_fabricEstimateLabel) {
            if (estimatedMeters <= 0.0) {
                m_fabricEstimateLabel->setText(
                    "Введите длину изделия и основные мерки — программа автоматически оценит расход ткани.");
            } else {
                QString estimateText = "Расчётная потребность в ткани: "
                    + QString::number(estimatedMeters, 'f', 2) + " м при ширине "
                    + QString::number(fabricWidth, 'f', 0) + " см. "
                    "Значение обновляется автоматически; мастер проверит расход по фасону и выкройке.";
                if (!atelier) {
                    const double available = m_customerFabricLengthSpin->value();
                    if (available <= 0.0) {
                        estimateText += "\nУкажите доступную длину своей ткани для проверки достаточности.";
                    } else if (available + 0.0001 < estimatedMeters) {
                        estimateText += "\nВНИМАНИЕ: имеющегося материала недостаточно (не хватает "
                            + QString::number(estimatedMeters - available, 'f', 2) + " м).";
                    } else {
                        estimateText += "\nИмеющегося материала достаточно.";
                    }
                }
                m_fabricEstimateLabel->setText(estimateText);
            }
        }
    } else {
        estimatedMeters = 0.0;
        m_quantitySpin->blockSignals(true);
        m_quantitySpin->setValue(0.0);
        m_quantitySpin->blockSignals(false);
        if (m_fabricEstimateLabel) m_fabricEstimateLabel->setText("Для ремонта расход материала определяется по выбранным операциям и уточняется мастером.");
    }

    std::shared_ptr<const Service> service = sewing
        ? std::static_pointer_cast<const Service>(std::make_shared<SewingService>())
        : std::static_pointer_cast<const Service>(std::make_shared<RepairService>());
    Order order(m_customerNameEdit ? m_customerNameEdit->text() : QString(), product, material, service, estimatedMeters);
    order.setMaterialSource(atelier ? MaterialSource::Atelier : MaterialSource::Customer);
    order.setUrgency(static_cast<Urgency>(m_urgencyCombo->currentData().toInt()));

    appendCheckedOperations(
        order,
        sewing ? m_extraServicesList : m_repairOperationsList,
        sewing ? "Услуга" : "Ремонт",
        sewing ? "Дополнительная услуга" : "Операция ремонта",
        !atelier);
    if (!sewing) {
        appendCheckedOperations(order, m_hardwareList, "Фурнитура", "Фурнитура", !atelier);
    }

    const auto result = PriceCalculator::calculatePreliminary(order);
    if (!result.isValid()) {
        m_priceLabel->setText("— ₽");
        m_priceDetailsLabel->setText(result.error);
        return;
    }
    m_priceLabel->setText(money(result.totalKopecks));
    QString details = "Работа и операции: " + money(result.laborKopecks + result.additionalOperationsKopecks)
        + "\nМатериал ателье: " + money(result.atelierMaterialKopecks)
        + "\nСрочность: ×" + QString::number(result.urgencyCoefficient, 'f', 1);
    if (!atelier) details += "\nСобственный материал клиента не включается в оплату ателье.";
    if (sewing) details += "\nРасход ткани ориентировочный и рассчитывается автоматически по меркам.";
    m_priceDetailsLabel->setText(details);
}

std::shared_ptr<Order> MainWindow::createOrderFromForm() const
{
    const bool sewing = m_serviceCombo->currentData().toString() == "sewing";
    const int productIndex = m_productCombo->currentIndex();
    const int materialIndex = m_materialCombo->currentIndex();

    if (productIndex < 0 || materialIndex < 0) {
        return {};
    }

    const auto product = m_catalog->products().at(static_cast<size_t>(productIndex));
    const Material material = m_catalog->materials().at(static_cast<size_t>(materialIndex));
    const std::shared_ptr<const Service> service = sewing
        ? std::static_pointer_cast<const Service>(std::make_shared<SewingService>())
        : std::static_pointer_cast<const Service>(std::make_shared<RepairService>());

    auto order = std::make_shared<Order>(
        m_customerNameEdit->text().trimmed(),
        product,
        material,
        service,
        m_quantitySpin->value());

    const auto materialSource = static_cast<MaterialSource>(
        m_materialSourceCombo->currentData().toInt());
    order->setCustomerPhone(m_customerPhoneEdit->text().trimmed());
    order->setCustomerWishes(m_customerWishesEdit->toPlainText().trimmed());
    order->setMaterialSource(materialSource);
    order->setUrgency(static_cast<Urgency>(m_urgencyCombo->currentData().toInt()));

    QStringList details;
    details << (sewing ? "Услуга: Пошив" : "Услуга: Ремонт");
    details << "Изделие: " + product->name();

    if (sewing) {
        details << "Ориентировочный расход ткани: "
            + QString::number(m_quantitySpin->value(), 'f', 2) + " м";

        if (materialSource == MaterialSource::Customer) {
            details << "Ширина собственной ткани: "
                + QString::number(m_fabricWidthSpin->value(), 'f', 0) + " см";
            details << "Доступная длина собственной ткани: "
                + QString::number(m_customerFabricLengthSpin->value(), 'f', 2) + " м";
        }

        for (const auto &entry : m_measurementInputs) {
            const auto *measurement = entry.second;
            if (!measurement->isHidden() && measurement->value() > 0.0) {
                details << entry.first + ": "
                    + QString::number(measurement->value(), 'f', 1) + " см";
            }
        }

        appendCheckedOperations(
            *order, m_extraServicesList, QString(), "Дополнительная услуга", false, &details);
    } else {
        appendCheckedOperations(
            *order, m_repairOperationsList, QString(), "Операция ремонта", false, &details);
        appendCheckedOperations(
            *order, m_hardwareList, "Фурнитура", "Фурнитура",
            materialSource == MaterialSource::Customer, &details);
    }

    order->setRequestDetails(details.join("\n"));

    const auto price = PriceCalculator::calculatePreliminary(*order);
    if (!price.isValid()) {
        return {};
    }

    order->setPreliminaryPrice(price.totalKopecks);
    return order;
}

void MainWindow::submitOrder()
{
    if (m_customerNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Не указано имя", "Введите имя клиента перед отправкой заявки.");
        return;
    }
    if (!m_customerPhoneEdit->hasAcceptableInput()) {
        QMessageBox::warning(this, "Не указан телефон", "Введите номер телефона полностью.");
        m_customerPhoneEdit->setFocus();
        return;
    }
    auto order = createOrderFromForm();
    if (!order) {
        QMessageBox::warning(this, "Ошибка", "Не удалось рассчитать заявку. Проверьте параметры.");
        return;
    }
    m_orders.push_back(order);
    refreshOrderLists();
    m_clientOrdersList->setCurrentRow(static_cast<int>(m_orders.size()) - 1);
    QMessageBox::information(this, "Заявка отправлена", "Заявка создана и появилась во вкладке «Мастер».");
}
