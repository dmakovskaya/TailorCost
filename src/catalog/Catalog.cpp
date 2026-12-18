#include "Catalog.h"

Catalog::Catalog()
{
    // Демонстрационные цены. Значения хранятся в копейках.
    m_products = {
        std::make_shared<Dress>(350000),
        std::make_shared<Trousers>(200000),
        std::make_shared<Skirt>(150000),
        std::make_shared<Shirt>(250000),
        std::make_shared<Coat>(600000)
    };

    m_materials = {
        {"cotton", "Хлопок", 50000, 1.0},
        {"linen", "Лён", 70000, 1.1},
        {"denim", "Джинсовая ткань", 80000, 1.15},
        {"silk", "Шёлк", 150000, 1.4},
        {"wool", "Шерсть", 120000, 1.3}
    };
}

const std::vector<std::shared_ptr<const Product>>& Catalog::products() const
{
    return m_products;
}

const std::vector<Material>& Catalog::materials() const
{
    return m_materials;
}
