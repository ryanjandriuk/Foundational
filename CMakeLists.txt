cmake_minimum_required(VERSION 3.20)

project(Logic VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(FOUNDATIONAL_SOURCES
    Foundational/NodeData.cpp
    Foundational/Reductions.cpp
    Foundational/StatementUtil.cpp
    Foundational/Statements.cpp
    Foundational/SetTheory.cpp
    Foundational/Reductions/BAReductions.cpp
)

add_library(Foundational STATIC ${FOUNDATIONAL_SOURCES})
add_library(Logic::Foundational ALIAS Foundational)
target_compile_features(Foundational PUBLIC cxx_std_20)
target_include_directories(Foundational
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if (MSVC)
    target_compile_options(Foundational PRIVATE /EHsc)
endif()

include(CTest)
if (BUILD_TESTING)
    function(add_logic_test target source test_name)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE Logic::Foundational)
        add_test(NAME ${test_name} COMMAND ${target})
    endfunction()

    add_logic_test(LogicTests tests/NodeEqualityTests.cpp NodeEquality)
    add_logic_test(LogicReductionTests tests/ReductionTests.cpp BooleanAndQuantifierReductions)
    add_logic_test(LogicReductionRuleTests tests/ReductionRuleTests.cpp IndividualReductionRules)
    add_logic_test(LogicSetTheoryTests tests/SetTheoryTests.cpp SetTheoryDefinitions)
    add_logic_test(LogicMainStatementTests tests/MainStatementTests.cpp MainStatements)
    set_tests_properties(MainStatements PROPERTIES TIMEOUT 60)
    add_logic_test(LogicSoundnessFuzzTests tests/SoundnessFuzzTests.cpp SoundnessFuzz)
    set_tests_properties(SoundnessFuzz PROPERTIES TIMEOUT 300)
endif()

install(
    TARGETS Foundational
    EXPORT LogicTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(
    DIRECTORY Foundational/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Foundational
    FILES_MATCHING PATTERN "*.h"
)
install(
    EXPORT LogicTargets
    FILE LogicConfig.cmake
    NAMESPACE Logic::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Logic
)

install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/Logic)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/LogicConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/LogicConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Logic
)

set(CPACK_PACKAGE_NAME Logic)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_GENERATOR ZIP)
include(CPack)
