#pragma once

#include <QString>

class Product
{
public:
    Product(QString id, QString name, qint64 basePriceKopecks);
    virtual ~Product() = default;

    QString id() const;
    QString name() const;
    qint64 basePriceKopecks() const;

    virtual QString description() const = 0;

private:
    QString m_id;
    QString m_name;
    qint64 m_basePriceKopecks;
};

class Dress final : public Product
{
public:
    explicit Dress(qint64 basePriceKopecks);
    QString description() const override;
};

class Trousers final : public Product
{
public:
    explicit Trousers(qint64 basePriceKopecks);
    QString description() const override;
};

class Skirt final : public Product
{
public:
    explicit Skirt(qint64 basePriceKopecks);
    QString description() const override;
};

class Shirt final : public Product
{
public:
    explicit Shirt(qint64 basePriceKopecks);
    QString description() const override;
};

class Coat final : public Product
{
public:
    explicit Coat(qint64 basePriceKopecks);
    QString description() const override;
};
