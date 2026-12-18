cmake_minimum_required(VERSION 3.21)
project(TailorCost VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(TailorCost
    src/main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/ClientTab.cpp
    src/ui/MasterTab.cpp
    src/ui/OrderIO.cpp
    src/ui/MainWindowHelpers.h
    src/models/Product.h
    src/models/Product.cpp
    src/models/Material.h
    src/models/Service.h
    src/models/Service.cpp
    src/models/Order.h
    src/models/Order.cpp
    src/catalog/Catalog.h
    src/catalog/Catalog.cpp
    src/pricing/PriceCalculator.h
    src/pricing/PriceCalculator.cpp
    src/pricing/FabricEstimator.h
    src/pricing/FabricEstimator.cpp
)

target_link_libraries(TailorCost PRIVATE Qt6::Widgets)


include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(TARGET Qt6::Test)
        add_executable(TailorCostTests
            tests/test_core.cpp
            src/models/Product.cpp
            src/models/Service.cpp
            src/models/Order.cpp
            src/pricing/PriceCalculator.cpp
            src/pricing/FabricEstimator.cpp
        )
        target_link_libraries(TailorCostTests PRIVATE Qt6::Core Qt6::Test)
        add_test(NAME TailorCostTests COMMAND TailorCostTests)
    else()
        message(WARNING "Qt6::Test не найден: модульные тесты не будут собраны. Установите компонент Qt Test.")
    endif()
endif()
