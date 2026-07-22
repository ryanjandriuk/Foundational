cmake_minimum_required(VERSION 3.20)

project(Logic LANGUAGES CXX)

set(FOUNDATIONAL_SOURCES
    Foundational/NodeData.cpp
    Foundational/Reductions.cpp
    Foundational/StatementUtil.cpp
    Foundational/Statements.cpp
    Foundational/SetTheory.cpp
    Foundational/Reductions/BAReductions.cpp
)

add_library(Foundational STATIC ${FOUNDATIONAL_SOURCES})
target_compile_features(Foundational PUBLIC cxx_std_20)
target_include_directories(Foundational PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(Logic main.cpp)
target_link_libraries(Logic PRIVATE Foundational)

include(CTest)
if (BUILD_TESTING)
    add_executable(LogicTests tests/NodeEqualityTests.cpp)
    target_link_libraries(LogicTests PRIVATE Foundational)
    add_test(NAME NodeEquality COMMAND LogicTests)

    add_executable(LogicReductionTests tests/ReductionTests.cpp)
    target_link_libraries(LogicReductionTests PRIVATE Foundational)
    add_test(NAME BooleanAndQuantifierReductions COMMAND LogicReductionTests)

    add_executable(LogicReductionRuleTests tests/ReductionRuleTests.cpp)
    target_link_libraries(LogicReductionRuleTests PRIVATE Foundational)
    add_test(NAME IndividualReductionRules COMMAND LogicReductionRuleTests)

    add_executable(LogicSetTheoryTests tests/SetTheoryTests.cpp)
    target_link_libraries(LogicSetTheoryTests PRIVATE Foundational)
    add_test(NAME SetTheoryDefinitions COMMAND LogicSetTheoryTests)

    add_test(NAME MainStatements COMMAND Logic)
    set_tests_properties(MainStatements PROPERTIES TIMEOUT 60)
endif()

if (MSVC)
    target_compile_options(Foundational PRIVATE /EHsc)
endif()