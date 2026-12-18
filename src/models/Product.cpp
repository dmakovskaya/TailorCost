#include "Product.h"
#include <utility>

Product::Product(QString id, QString name, qint64 basePriceKopecks)
    : m_id(std::move(id)),
      m_name(std::move(name)),
      m_basePriceKopecks(basePriceKopecks)
{
}

QString Product::id() const { return m_id; }
QString Product::name() const { return m_name; }
qint64 Product::basePriceKopecks() const { return m_basePriceKopecks; }

Dress::Dress(qint64 price) : Product("dress", "Платье", price) {}
QString Dress::description() const { return "Индивидуальный пошив платья"; }

Trousers::Trousers(qint64 price) : Product("trousers", "Брюки", price) {}
QString Trousers::description() const { return "Индивидуальный пошив брюк"; }

Skirt::Skirt(qint64 price) : Product("skirt", "Юбка", price) {}
QString Skirt::description() const { return "Индивидуальный пошив юбки"; }

Shirt::Shirt(qint64 price) : Product("shirt", "Рубашка", price) {}
QString Shirt::description() const { return "Индивидуальный пошив рубашки"; }

Coat::Coat(qint64 price) : Product("coat", "Пальто", price) {}
QString Coat::description() const { return "Индивидуальный пошив пальто"; }
