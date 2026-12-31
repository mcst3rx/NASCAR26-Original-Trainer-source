cmake_minimum_required(VERSION 3.20)
project(HistoricalTrainerReconstruction LANGUAGES CXX)
add_library(HistoricalTrainer STATIC
    HistoricalTrainer.cpp EvidenceData.cpp Scanner.cpp Allocation.cpp)
target_compile_features(HistoricalTrainer PUBLIC cxx_std_17)
target_include_directories(HistoricalTrainer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(HistoricalTrainer PRIVATE /W4 /utf-8)
endif()
# No executable, live OS adapter, test runner, network access or post-build action.
