cmake_minimum_required(VERSION 3.16)
project(facial-lock-gstreamer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(facial-lock-gstreamer
  src/main.cpp
  src/pipeline.cpp
  src/frame_processor.cpp)
find_package(OpenCV REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED IMPORTED_TARGET
gstreamer-1.0
gstreamer-app-1.0
gstreamer-video-1.0)

target_link_libraries(facial-lock-gstreamer PRIVATE PkgConfig::GST ${OpenCV_LIBS})
target_include_directories(facial-lock-gstreamer PRIVATE ${OpenCV_INCLUDE_DIRS} include)
target_compile_definitions(facial-lock-gstreamer PRIVATE MODELS_DIR="${CMAKE_SOURCE_DIR}/models")
