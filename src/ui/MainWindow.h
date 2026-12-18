#pragma once

#include <QMainWindow>
#include <memory>
#include <vector>
#include <map>

#include "../models/Order.h"

class QComboBox;
class QDoubleSpinBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QCheckBox;
class QListWidget;
class QGroupBox;
class QStackedWidget;
class Catalog;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QWidget *buildClientTab();
    QWidget *buildMasterTab();
    void updateEstimate();
    void submitOrder();
    void refreshOrderLists();
    void selectMasterOrder(int row);
    void approveMasterOrder();
    void rejectMasterOrder();
    void approveClientOrder();
    void rejectClientOrder();
    QString statusText(OrderStatus status) const;
    std::shared_ptr<Order> createOrderFromForm() const;
    void loadOrders();
    void saveOrders() const;

    Catalog *m_catalog = nullptr;
    QComboBox *m_serviceCombo = nullptr;
    QComboBox *m_productCombo = nullptr;
    QComboBox *m_materialCombo = nullptr;
    QComboBox *m_materialSourceCombo = nullptr;
    QComboBox *m_urgencyCombo = nullptr;
    QComboBox *m_repairOperationCombo = nullptr;
    QDoubleSpinBox *m_quantitySpin = nullptr;
    QLineEdit *m_customerNameEdit = nullptr;
    QLineEdit *m_customerPhoneEdit = nullptr;
    QPlainTextEdit *m_customerWishesEdit = nullptr;
    QCheckBox *m_addRepairOperationCheck = nullptr;
    QWidget *m_sewingPanel = nullptr;
    QWidget *m_repairPanel = nullptr;
    QListWidget *m_repairOperationsList = nullptr;
    QListWidget *m_extraServicesList = nullptr;
    QListWidget *m_hardwareList = nullptr;
    QDoubleSpinBox *m_fabricWidthSpin = nullptr;
    QDoubleSpinBox *m_customerFabricLengthSpin = nullptr;
    QLabel *m_fabricEstimateLabel = nullptr;
    std::map<QString, QDoubleSpinBox*> m_measurementInputs;
    QLabel *m_priceLabel = nullptr;
    QLabel *m_priceDetailsLabel = nullptr;

    QStackedWidget *m_masterStack = nullptr;
    QWidget *m_masterListPage = nullptr;
    QWidget *m_masterDetailPage = nullptr;
    QListWidget *m_masterOrdersList = nullptr;
    QLabel *m_masterOrderDetails = nullptr;
    QComboBox *m_complexityCombo = nullptr;
    QDoubleSpinBox *m_customWorkSpin = nullptr;
    QDateEdit *m_startDateEdit = nullptr;
    QLabel *m_masterFinalPrice = nullptr;
    QListWidget *m_clientOrdersList = nullptr;
    QLabel *m_clientOrderDetails = nullptr;

    std::vector<std::shared_ptr<Order>> m_orders;
    int m_selectedMasterOrder = -1;
    int m_selectedClientOrder = -1;
};
