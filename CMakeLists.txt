cmake_minimum_required(VERSION 3.16)
project(CourseRegistration VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(course_registration_core STATIC
    # Structures
    src/core/structures/HashTable.cpp
    src/core/structures/DoublyLinkedList.cpp
    src/core/structures/IndexedMaxHeap.cpp
    src/core/structures/Trie.cpp
    src/core/structures/UnionFind.cpp

    # Repositories
    src/core/repositories/CourseStore.cpp
    src/core/repositories/StudentStore.cpp
    src/core/repositories/CurriculumStore.cpp

    # Modules
    src/core/modules/CourseLookup.cpp
    src/core/modules/Waitlist.cpp
    src/core/modules/CourseRangeIndex.cpp
    src/core/modules/CourseGroupIndex.cpp
    src/core/modules/EligibilityChecker.cpp
    src/core/modules/ScheduleBitmask.cpp
    src/core/modules/OverloadManager.cpp
    src/core/modules/AlternativeSuggestion.cpp
    src/core/modules/PrefixSearch.cpp
    src/core/modules/EquivalenceManager.cpp
    src/core/modules/OperationLog.cpp

    # Coordinator
    src/core/coordinator/Registration.cpp
    src/core/coordinator/CourseAdministration.cpp
    src/core/coordinator/CapacityManagement.cpp
    src/core/coordinator/BulkLoader.cpp

    # Persistence & Presentation
    src/persistence/JsonLoader.cpp
    src/persistence/JsonWriter.cpp
    src/presentation/CliApp.cpp
)

target_include_directories(course_registration_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(course_registration_core PRIVATE /W4)
else()
    target_compile_options(course_registration_core PRIVATE -Wall -Wextra)
endif()

add_executable(course_registration
    src/main.cpp
)
target_link_libraries(course_registration PRIVATE course_registration_core)

add_executable(course_registration_bench
    benchmark/benchmark_main.cpp
)
target_link_libraries(course_registration_bench PRIVATE course_registration_core)

add_executable(benchmark_mc1
    benchmark/benchmark_mc1.cpp
)
target_link_libraries(benchmark_mc1 PRIVATE course_registration_core)

add_executable(benchmark_mc2a
    benchmark/benchmark_mc2a.cpp
)
target_link_libraries(benchmark_mc2a PRIVATE course_registration_core)

add_executable(benchmark_mc2b
    benchmark/benchmark_mc2b.cpp
)
target_link_libraries(benchmark_mc2b PRIVATE course_registration_core)

add_executable(benchmark_yc5
    benchmark/benchmark_yc5.cpp
)
target_link_libraries(benchmark_yc5 PRIVATE course_registration_core)

add_executable(benchmark_trie
    benchmark/benchmark_trie.cpp
)
target_link_libraries(benchmark_trie PRIVATE course_registration_core)

enable_testing()

add_executable(test_unit_smoke
    tests/unit/test_smoke.cpp
)
target_link_libraries(test_unit_smoke PRIVATE course_registration_core)
add_test(NAME UnitSmokeTest COMMAND test_unit_smoke)

add_executable(test_hashtable
    tests/unit/test_hashtable.cpp
)
target_link_libraries(test_hashtable PRIVATE course_registration_core)
add_test(NAME HashTableUnitTest COMMAND test_hashtable)

add_executable(test_course_store
    tests/unit/test_course_store.cpp
)
target_link_libraries(test_course_store PRIVATE course_registration_core)
add_test(NAME CourseStoreUnitTest COMMAND test_course_store)

add_executable(test_waitlist
    tests/unit/test_waitlist.cpp
)
target_link_libraries(test_waitlist PRIVATE course_registration_core)
add_test(NAME WaitlistUnitTest COMMAND test_waitlist)

add_executable(test_integration_smoke
    tests/integration/test_integration_smoke.cpp
)
target_link_libraries(test_integration_smoke PRIVATE course_registration_core)
add_test(NAME IntegrationSmokeTest COMMAND test_integration_smoke WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(test_core_registration
    tests/integration/test_core_registration.cpp
)
target_link_libraries(test_core_registration PRIVATE course_registration_core)
add_test(NAME CoreRegistrationIntegrationTest COMMAND test_core_registration)

add_executable(test_indexed_max_heap
    tests/unit/test_IndexedMaxHeap.cpp
)
target_link_libraries(test_indexed_max_heap PRIVATE course_registration_core)
add_test(NAME IndexedMaxHeapUnitTest COMMAND test_indexed_max_heap)

add_executable(test_overload_manager
    tests/unit/test_overload_manager.cpp
)
target_link_libraries(test_overload_manager PRIVATE course_registration_core)
add_test(NAME OverloadManagerUnitTest COMMAND test_overload_manager)

add_executable(test_alternative_suggestion
    tests/unit/test_alternative_suggestion.cpp
)
target_link_libraries(test_alternative_suggestion PRIVATE course_registration_core)
add_test(NAME AlternativeSuggestionUnitTest COMMAND test_alternative_suggestion)

add_executable(test_capacity_management
    tests/unit/test_capacity_management.cpp
)
target_link_libraries(test_capacity_management PRIVATE course_registration_core)
add_test(NAME CapacityManagementIntegrationTest COMMAND test_capacity_management)

add_executable(test_union_find
    tests/unit/test_union_find.cpp
)
target_link_libraries(test_union_find PRIVATE course_registration_core)
add_test(NAME UnionFindUnitTest COMMAND test_union_find)

add_executable(test_equivalence_manager
    tests/unit/test_equivalence_manager.cpp
)
target_link_libraries(test_equivalence_manager PRIVATE course_registration_core)
add_test(NAME EquivalenceManagerUnitTest COMMAND test_equivalence_manager)

add_executable(test_json_io
    tests/unit/test_json_io.cpp
)
target_link_libraries(test_json_io PRIVATE course_registration_core)
add_test(NAME JsonIoUnitTest COMMAND test_json_io)

add_executable(test_bulk_loader
    tests/unit/test_bulk_loader.cpp
)
target_link_libraries(test_bulk_loader PRIVATE course_registration_core)
add_test(NAME BulkLoaderUnitTest COMMAND test_bulk_loader)

add_executable(test_persistence_roundtrip
    tests/integration/test_persistence_roundtrip.cpp
)
target_link_libraries(test_persistence_roundtrip PRIVATE course_registration_core)
add_test(NAME PersistenceRoundtripIntegrationTest COMMAND test_persistence_roundtrip)

add_executable(test_tuong_modules
    tests/unit/test_tuong_modules.cpp
)
target_link_libraries(test_tuong_modules PRIVATE course_registration_core)
add_test(NAME TuongModulesUnitTest COMMAND test_tuong_modules)

add_executable(test_trie
    tests/unit/test_trie.cpp
)
target_link_libraries(test_trie PRIVATE course_registration_core)
add_test(NAME TrieUnitTest COMMAND test_trie)
