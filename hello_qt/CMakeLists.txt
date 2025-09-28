find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(OpenCV REQUIRED COMPONENTS core imgproc)  # sem imgcodecs

add_executable(opentwinpcb_app
  main.cpp mainwindow.cpp mainwindow.h
  imagelabel.cpp imagelabel.h
  # ... seus .cpp/.h
)

target_link_libraries(opentwinpcb_app PRIVATE
  Qt6::Core Qt6::Gui Qt6::Widgets
  opencv_core opencv_imgproc   # sem opencv_imgcodecs
)
