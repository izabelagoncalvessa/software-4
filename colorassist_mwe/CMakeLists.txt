cmake_minimum_required(VERSION 3.21)
project(OpenTwinPCB_App CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(OpenCV REQUIRED COMPONENTS core imgproc)

add_executable(opentwinpcb_app
    main.cpp
    mainwindow.h mainwindow.cpp
    imagelabel.h imagelabel.cpp
    engine.h engine.cpp
    qimage_to_mat.h
)

target_link_libraries(opentwinpcb_app PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets
    ${OpenCV_LIBS}
)
