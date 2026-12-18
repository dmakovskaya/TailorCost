#pragma once

#include "../models/Material.h"
#include "../models/Product.h"
#include <memory>
#include <vector>
//справочники услуг, материалов, тарифов и фурнитуры
class Catalog
{
public:
    Catalog();

    const std::vector<std::shared_ptr<const Product>>& products() const;
    const std::vector<Material>& materials() const;

private:
    std::vector<std::shared_ptr<const Product>> m_products;
    std::vector<Material> m_materials;
};
