cmake_minimum_required(VERSION 3.20)

project(Foundational VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

option(FOUNDATIONAL_ENABLE_WARNINGS "Build with a high compiler warning level" OFF)
if (FOUNDATIONAL_ENABLE_WARNINGS)
    if (MSVC)
        add_compile_options(/W4)
    else()
        add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)
    endif()
endif()

set(FOUNDATIONAL_SOURCES
    Foundational/NodeData.cpp
    Foundational/Reductions.cpp
    Foundational/StatementUtil.cpp
    Foundational/Statements.cpp
    Foundational/SetTheory.cpp
    Foundational/Tableau.cpp
    Foundational/Reductions/BooleanReductions.cpp
)

add_library(Foundational STATIC ${FOUNDATIONAL_SOURCES})
add_library(Foundational::Foundational ALIAS Foundational)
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
    function(add_foundational_test target source test_name)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE Foundational::Foundational)
        add_test(NAME ${test_name} COMMAND ${target})
    endfunction()

    add_foundational_test(FoundationalTests tests/NodeEqualityTests.cpp NodeEquality)
    add_foundational_test(FoundationalReductionTests tests/ReductionTests.cpp BooleanAndQuantifierReductions)
    add_foundational_test(FoundationalReductionRuleTests tests/ReductionRuleTests.cpp IndividualReductionRules)
    add_foundational_test(FoundationalSetTheoryTests tests/SetTheoryTests.cpp SetTheoryDefinitions)
    add_foundational_test(FoundationalMainStatementTests tests/MainStatementTests.cpp MainStatements)
    set_tests_properties(MainStatements PROPERTIES TIMEOUT 120)
    add_foundational_test(FoundationalProofTests tests/ProofTests.cpp Proofs)
    set_tests_properties(Proofs PROPERTIES TIMEOUT 120)
    add_foundational_test(FoundationalSoundnessFuzzTests tests/SoundnessFuzzTests.cpp SoundnessFuzz)
    set_tests_properties(SoundnessFuzz PROPERTIES TIMEOUT 300)
endif()

option(FOUNDATIONAL_BUILD_EXAMPLES "Build the Foundational example projects" ON)
if (FOUNDATIONAL_BUILD_EXAMPLES)
    add_subdirectory(examples/tautology_proofs)
    if (BUILD_TESTING)
        add_test(NAME TautologyProofs COMMAND FoundationalTautologyProofs)
    endif()
endif()

install(
    TARGETS Foundational
    EXPORT FoundationalTargets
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
    EXPORT FoundationalTargets
    FILE FoundationalConfig.cmake
    NAMESPACE Foundational::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Foundational
)

install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/Foundational)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/FoundationalConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/FoundationalConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Foundational
)

set(CPACK_PACKAGE_NAME Foundational)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_GENERATOR ZIP)
include(CPack)
