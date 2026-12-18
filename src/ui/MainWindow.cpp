#include "MainWindow.h"
#include "../catalog/Catalog.h"
#include "../models/Order.h"
#include "../models/Service.h"
#include "../pricing/PriceCalculator.h"
#include "../pricing/FabricEstimator.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QDate>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QColor>
#include <QAbstractSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QListWidget>
#include <QInputDialog>
#include <cmath>
#include <QWidget>
#include <QScrollArea>
#include <QGroupBox>
#include <QStackedWidget>
#include <QListWidgetItem>
#include <QDoubleValidator>
#include <QStringList>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>
#include <memory>

namespace {
QFrame *makeCard(const QString &title, QVBoxLayout *parentLayout)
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

QString money(qint64 kopecks)
{
    return QString::number(static_cast<double>(kopecks) / 100.0, 'f', 2) + " ₽";
}

QString dateTimeToJson(const QDateTime &value)
{
    return value.isValid() ? value.toString(Qt::ISODateWithMs) : QString();
}

QDateTime dateTimeFromJson(const QJsonValue &value)
{
    return value.toString().isEmpty() ? QDateTime()
                                      : QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
}

QString dateToJson(const QDate &value)
{
    return value.isValid() ? value.toString(Qt::ISODate) : QString();
}

QDate dateFromJson(const QJsonValue &value)
{
    return value.toString().isEmpty() ? QDate()
                                     : QDate::fromString(value.toString(), Qt::ISODate);
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_catalog(new Catalog)
{
    setWindowTitle("TailorCost — расчёт стоимости услуг ателье");
    resize(1040, 720);
    setMinimumSize(850, 620);

    auto *tabs = new QTabWidget(this);
    tabs->setDocumentMode(true);
    tabs->addTab(buildClientTab(), "  Клиент  ");
    tabs->addTab(buildMasterTab(), "  Мастер  ");
    setCentralWidget(tabs);

    setStyleSheet(R"(
        QMainWindow, QWidget { background: #101522; color: #e8edf7; font-family: "Segoe UI"; font-size: 10pt; }
        QTabWidget::pane { border: 1px solid #28334a; border-radius: 12px; top: -1px; background: #151d2d; }
        QTabBar::tab { background: #1b263a; color: #9eacc4; padding: 13px 26px; margin-right: 6px; border-top-left-radius: 9px; border-top-right-radius: 9px; }
        QTabBar::tab:selected { background: #243a59; color: #62d7f5; border-bottom: 2px solid #35c5e8; }
        QFrame#card { background: #192438; border: 1px solid #2a3a55; border-radius: 14px; }
        QLabel#appTitle { color: #f2f6ff; font-size: 22pt; font-weight: 700; }
        QLabel#subtitle { color: #91a2bd; font-size: 10pt; }
        QLabel#sectionTitle { color: #70d8f2; font-size: 12pt; font-weight: 700; }
        QLabel#price { color: #a78bfa; font-size: 25pt; font-weight: 700; }
        QLabel#muted { color: #91a2bd; }
        QLineEdit, QPlainTextEdit, QComboBox, QDoubleSpinBox { background: #101a2b; border: 1px solid #344763; border-radius: 8px; padding: 9px 10px; min-height: 20px; selection-background-color: #326b9b; }
        QDoubleSpinBox QLineEdit { color: #e8edf7; background: transparent; border: 0; padding: 0; min-height: 18px; selection-background-color: #326b9b; }
        QComboBox::drop-down { border: 0; width: 26px; }
        QComboBox QAbstractItemView { background: #192438; color: #e8edf7; selection-background-color: #285b83; border: 1px solid #344763; }
        QPushButton { background: #246b91; color: white; border: 0; border-radius: 9px; padding: 11px 18px; font-weight: 600; }
        QPushButton:hover { background: #2d83ae; }
        QPushButton#secondary { background: #352e59; color: #d8ccff; }
        QPushButton#secondary:hover { background: #493d78; }
        QCheckBox { spacing: 9px; color: #c4cee0; }
        QCheckBox::indicator { width: 17px; height: 17px; }
    )");

    loadOrders();
    refreshOrderLists();
}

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

    // Sewing-specific measurements: only the relevant set is shown for the selected garment.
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
        // Оставляем видимые стрелки и явно разрешаем ввод с клавиатуры.
        spin->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        spin->setAlignment(Qt::AlignLeft);
        spin->setReadOnly(false);
        spin->setEnabled(true);
        spin->setFocusPolicy(Qt::StrongFocus);
        // QAbstractSpinBox::lineEdit() защищённый метод, поэтому
        // настраиваем ввод через публичные методы самого QDoubleSpinBox.
        m_measurementInputs[key] = spin; measureForm->addRow(key, spin);
        connect(spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ updateEstimate(); });
    }
    qobject_cast<QVBoxLayout *>(measureCard->layout())->addLayout(measureForm);

    // Параметры ткани размещены прямо в карточке мерок и нужны только при своей ткани.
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

    // Repair-specific controls, never shown in the sewing flow.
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
    connect(clearButton, &QPushButton::clicked, this, [this](){ m_customerNameEdit->clear(); m_customerPhoneEdit->clear(); m_customerWishesEdit->clear(); for(auto &entry:m_measurementInputs) entry.second->setValue(0); m_customerFabricLengthSpin->setValue(0); m_fabricWidthSpin->setValue(150); m_extraServicesList->clearSelection(); for(int i=0;i<m_extraServicesList->count();++i)m_extraServicesList->item(i)->setCheckState(Qt::Unchecked); for(int i=0;i<m_repairOperationsList->count();++i)m_repairOperationsList->item(i)->setCheckState(Qt::Unchecked); for(int i=0;i<m_hardwareList->count();++i)m_hardwareList->item(i)->setCheckState(Qt::Unchecked); updateEstimate(); });
    connect(m_clientOrdersList, &QListWidget::currentRowChanged, this, [this](int row){ m_selectedClientOrder=row; if(row<0||row>=static_cast<int>(m_orders.size())){m_clientOrderDetails->setText("Выберите заявку, чтобы увидеть её статус и итоговую цену.");return;} const auto&o=m_orders[static_cast<size_t>(row)]; QString info="Статус: "+statusText(o->status()) + "\nЗаявка создана: " + o->createdAt().toString("dd.MM.yyyy HH:mm");
        if(o->masterApprovedAt().isValid()) info += "\nЦена утверждена мастером: " + o->masterApprovedAt().toString("dd.MM.yyyy HH:mm");
        if(o->clientApprovedAt().isValid()) info += "\nЦена принята клиентом: " + o->clientApprovedAt().toString("dd.MM.yyyy HH:mm");
        if(o->plannedStartDate().isValid()) info += "\nНачало работы: " + o->plannedStartDate().toString("dd.MM.yyyy") + "\nОжидаемая готовность: " + o->plannedReadyFrom().toString("dd.MM.yyyy") + " — " + o->plannedReadyTo().toString("dd.MM.yyyy");
        if(o->finalPrice()>0)info+="\nИтоговая цена: "+money(o->finalPrice()); if(!o->rejectionReason().isEmpty())info+="\nПричина отказа: "+o->rejectionReason(); m_clientOrderDetails->setText(info); });
    connect(acceptButton,&QPushButton::clicked,this,&MainWindow::approveClientOrder); connect(declineButton,&QPushButton::clicked,this,&MainWindow::rejectClientOrder);
    m_sewingPanel->setVisible(true);
    m_customerFabricLengthSpin->setVisible(false);
    m_fabricWidthSpin->setVisible(false);
    if (auto *l = measureForm->labelForField(m_customerFabricLengthSpin)) l->setVisible(false);
    if (auto *l = measureForm->labelForField(m_fabricWidthSpin)) l->setVisible(false);
    m_repairPanel->setVisible(false);
    scroll->setWidget(page); updateEstimate(); return scroll;
}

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
        // Для ткани ателье используется базовая ширина 150 см.
        // Для собственной ткани учитываются введённые ширина и доступная длина.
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

    auto appendChecked = [&](QListWidget *list, const QString &kind) {
        if (!list) return;
        for (int i = 0; i < list->count(); ++i) {
            auto *it = list->item(i);
            if (it->checkState() != Qt::Checked) continue;
            AdditionalOperation op;
            op.name = kind + ": " + it->text();
            op.priceKopecks = it->data(Qt::UserRole).toLongLong();
            if (kind == "Фурнитура" && !atelier) op.priceKopecks = 0;
            if (op.priceKopecks == 0 && !(kind == "Фурнитура" && !atelier)) {
                const QString text = it->text();
                if (text.contains("1 200")) op.priceKopecks = 120000;
                else if (text.contains("900")) op.priceKopecks = 90000;
                else if (text.contains("500")) op.priceKopecks = 50000;
                else if (text.contains("400")) op.priceKopecks = 40000;
                else if (text.contains("350")) op.priceKopecks = 35000;
            }
            op.recognized = true;
            order.addAdditionalOperation(op);
        }
    };
    appendChecked(sewing ? m_extraServicesList : m_repairOperationsList, sewing ? "Услуга" : "Ремонт");
    if (!sewing) appendChecked(m_hardwareList, "Фурнитура");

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

std::shared_ptr<Order> MainWindow::createOrderFromForm() const
{
    const bool sewing=m_serviceCombo->currentData().toString()=="sewing";
    const int pi=m_productCombo->currentIndex(),mi=m_materialCombo->currentIndex(); if(pi<0||mi<0)return{};
    const auto product=m_catalog->products().at(static_cast<size_t>(pi)); const Material material=m_catalog->materials().at(static_cast<size_t>(mi));
    std::shared_ptr<const Service> service=sewing?std::static_pointer_cast<const Service>(std::make_shared<SewingService>()):std::static_pointer_cast<const Service>(std::make_shared<RepairService>());
    auto order=std::make_shared<Order>(m_customerNameEdit->text().trimmed(),product,material,service,m_quantitySpin->value());
    order->setCustomerPhone(m_customerPhoneEdit->text().trimmed());
    order->setCustomerWishes(m_customerWishesEdit->toPlainText().trimmed());
    order->setMaterialSource(static_cast<MaterialSource>(m_materialSourceCombo->currentData().toInt())); order->setUrgency(static_cast<Urgency>(m_urgencyCombo->currentData().toInt()));
    QStringList details;
    details << (QStringLiteral("Услуга: ")
              + (sewing ? QStringLiteral("Пошив")
                        : QStringLiteral("Ремонт")));
    details << (QStringLiteral("Изделие: ") + product->name());
    if(sewing){
        details << ("Ориентировочный расход ткани: " + QString::number(m_quantitySpin->value(),'f',2) + " м");
        if (order->materialSource() == MaterialSource::Customer) {
            details << ("Ширина собственной ткани: "
                        + QString::number(m_fabricWidthSpin->value(), 'f', 0) + " см");
            details << ("Доступная длина собственной ткани: "
                        + QString::number(m_customerFabricLengthSpin->value(), 'f', 2) + " м");
        }
        for(const auto&e:m_measurementInputs) if(!e.second->isHidden() && e.second->value()>0)
            details << e.first + ": " + QString::number(e.second->value(),'f',1) + " см";
    }
    auto addItems=[&](QListWidget*list,const QString&prefix){if(!list)return;for(int i=0;i<list->count();++i){auto*it=list->item(i);if(it->checkState()!=Qt::Checked)continue;AdditionalOperation op;op.name=it->text();op.priceKopecks=it->data(Qt::UserRole).toLongLong();if(prefix=="Фурнитура" && m_materialSourceCombo->currentData().toInt()==static_cast<int>(MaterialSource::Customer))op.priceKopecks=0;if(op.priceKopecks==0 && !(prefix=="Фурнитура" && m_materialSourceCombo->currentData().toInt()==static_cast<int>(MaterialSource::Customer))){QString t=it->text();if(t.contains("1 200"))op.priceKopecks=120000;else if(t.contains("900"))op.priceKopecks=90000;else if(t.contains("500"))op.priceKopecks=50000;else if(t.contains("400"))op.priceKopecks=40000;else if(t.contains("350"))op.priceKopecks=35000;}op.recognized=true;order->addAdditionalOperation(op);details<<prefix+": "+it->text();}};
    if(sewing)addItems(m_extraServicesList,"Дополнительная услуга");else{addItems(m_repairOperationsList,"Операция ремонта");addItems(m_hardwareList,"Фурнитура");}
    order->setRequestDetails(details.join("\n"));
    const auto price=PriceCalculator::calculatePreliminary(*order);if(!price.isValid())return{};order->setPreliminaryPrice(price.totalKopecks);return order;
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

        QString info = "Клиент: " + o->customerName()
            + "\nТелефон: " + o->customerPhone()
            + "\nПредварительная цена: " + money(o->preliminaryPrice())
            + "\nСоздана: " + o->createdAt().toString("dd.MM.yyyy HH:mm");

        if (o->firstReadAt().isValid()) {
            info += "\nПрочитана: " + o->firstReadAt().toString("dd.MM.yyyy HH:mm");
        }

        if (!o->requestDetails().isEmpty()) {
            info += "\n\nТехническое задание:\n" + o->requestDetails();
        }

        if (!o->customerWishes().isEmpty()) {
            info += "\n\nПожелания клиента:\n" + o->customerWishes();
        }

        if (o->plannedStartDate().isValid()) {
            info += "\n\nНачало работы: "
                + o->plannedStartDate().toString("dd.MM.yyyy");
            if (o->plannedReadyFrom().isValid() && o->plannedReadyTo().isValid()) {
                info += "\nОжидаемая готовность: "
                    + o->plannedReadyFrom().toString("dd.MM.yyyy")
                    + " — "
                    + o->plannedReadyTo().toString("dd.MM.yyyy");
            }
        }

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
        info += "\n\nНачало работы: "
            + order.plannedStartDate().toString("dd.MM.yyyy");
        if (order.plannedReadyFrom().isValid() && order.plannedReadyTo().isValid()) {
            info += "\nОжидаемая готовность: "
                + order.plannedReadyFrom().toString("dd.MM.yyyy")
                + " — "
                + order.plannedReadyTo().toString("dd.MM.yyyy");
        }
    }

    if (m_masterOrderDetails) {
        m_masterOrderDetails->setText(info);
    }
    const auto preview = PriceCalculator::calculateFinal(order, 0);
    m_masterFinalPrice->setText("Предварительная цена: " + money(order.preliminaryPrice())
        + (preview.isValid() ? "\nПосле оценки мастера: " + money(preview.totalKopecks) : QString()));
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
