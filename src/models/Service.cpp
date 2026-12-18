#include "Service.h"
#include <utility>

Service::Service(QString name) : m_name(std::move(name)) {}
QString Service::name() const { return m_name; }

SewingService::SewingService() : Service("Пошив") {}
QString SewingService::description() const { return "Индивидуальный пошив нового изделия"; }

RepairService::RepairService() : Service("Ремонт") {}
QString RepairService::description() const { return "Ремонт и изменение готовой одежды"; }
