#include "MainWindow.h"
#include "../catalog/Catalog.h"

#include <QTabWidget>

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
