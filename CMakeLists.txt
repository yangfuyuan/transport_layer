cmake_minimum_required(VERSION 3.10)
project(transport_layer)
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

find_package(ASIO REQUIRED)
include(cmake/glog.cmake)

###########
## Build ##
###########

include_directories(
  include
  ${GLOG_INCLUDE_DIRS}
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

file(GLOB TRANSPORT_HEADERS
  "${CMAKE_CURRENT_SOURCE_DIR}/include/transport_layer/*.hpp"
)

file(GLOB TRANSPORT_SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(transport_layer SHARED
  ${TRANSPORT_SOURCES}
  ${TRANSPORT_HEADERS}
)
target_include_directories(transport_layer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${ASIO_INCLUDE_DIRS}>
  $<BUILD_INTERFACE:${GLOG_INCLUDE_DIRS}>
  $<INSTALL_INTERFACE:include>)

target_link_libraries(transport_layer ${GLOG_LIBRARIES})


add_executable(demo examples/demo.cpp)
target_include_directories(demo
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${ASIO_INCLUDE_DIRS}
    ${GLOG_INCLUDE_DIRS}
)

target_link_libraries(demo
  transport_layer
)

#############
## Install ##
#############
install(DIRECTORY include/ DESTINATION include)

# ========== 安装规则 ==========
install(TARGETS transport_layer
    EXPORT transport_layerTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

install(TARGETS demo RUNTIME DESTINATION bin)

install(EXPORT transport_layerTargets
  FILE transport_layerTargets.cmake
  NAMESPACE transport_layer::
  DESTINATION lib/cmake/transport_layer
)

install(DIRECTORY cmake
  DESTINATION share/${PROJECT_NAME})
