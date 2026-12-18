cmake_minimum_required(VERSION 3.17)
project(yolov8-sample)

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-fPIC -Wall -O2)

add_executable(${PROJECT_NAME} sample.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/opencv_420/include)

target_link_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/opencv_420/lib/aarch64_Linux)

target_link_libraries(${PROJECT_NAME} PRIVATE dl opencv_world)


# install
set(INSTALL_NAME yolov8)
set(CMAKE_INSTALL_PREFIX ../install)
install(TARGETS ${PROJECT_NAME} DESTINATION ${INSTALL_NAME})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/model/yolov8n_linux.dla DESTINATION ${INSTALL_NAME})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/opencv_420/lib/aarch64_Linux/libopencv_world.so DESTINATION ${INSTALL_NAME})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/bus.jpg DESTINATION ${INSTALL_NAME})


