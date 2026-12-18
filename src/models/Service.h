#pragma once

#include <QString>
//услуга
class Service
{
public:
    explicit Service(QString name);
    virtual ~Service() = default;

    QString name() const;
    virtual QString description() const = 0;

private:
    QString m_name;
};

class SewingService final : public Service
{
public:
    SewingService();
    QString description() const override;
};

class RepairService final : public Service
{
public:
    RepairService();
    QString description() const override;
};
