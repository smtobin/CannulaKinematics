cmake_minimum_required(VERSION 3.12)
project(cannula_kinematics)
set(CMAKE_BUILD_TYPE Release)
add_definitions(-std=c++14) # use C++14

find_package(Eigen3 REQUIRED NO_MODULE) # sets ${EIGEN3_INCLUDE_DIR}
find_package(Boost REQUIRED) # sets ${Boost_INCLUDE_DIR}

include_directories(
  include
  ${EIGEN3_INCLUDE_DIR}
  ${Boost_INCLUDE_DIR}
)

file(GLOB SOURCES "src/*.cpp")
# add_library(cannula_kinematics SHARED ${SOURCES})
# target_link_libraries(cannula_kinematics Eigen3::Eigen)

add_executable(Test ${SOURCES})
target_link_libraries(Test Eigen3::Eigen)

#add_library(cannula_kinematics SHARED 
#  src/DynamicMemoryBlock.cpp
#  src/ReferenceCannulaKinematics.cpp
#  src/Rk8_Coeffs.cpp
#  src/TaggedInterval.cpp
#)

