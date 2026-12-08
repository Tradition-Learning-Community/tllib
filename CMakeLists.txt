cmake_minimum_required(VERSION 3.27)
project(tllib VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

# Opt-in toolchain modes. Default redistributable builds retain their baseline ISA.
option(TLLIB_ENABLE_IPO "Enable compiler-supported IPO/LTO in Release builds" OFF)
option(TLLIB_ENABLE_TSAN "Instrument native tests with ThreadSanitizer" OFF)
if(TLLIB_ENABLE_IPO AND TLLIB_ENABLE_TSAN)
  message(FATAL_ERROR "Qualify IPO and ThreadSanitizer in separate builds")
endif()
if(TLLIB_ENABLE_IPO)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT _tllib_ipo OUTPUT _tllib_ipo_error LANGUAGES CXX)
  if(NOT _tllib_ipo)
    message(FATAL_ERROR "IPO unavailable: ${_tllib_ipo_error}")
  endif()
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()
if(TLLIB_ENABLE_TSAN)
  if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$" OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "ThreadSanitizer mode requires GCC or Clang on Linux")
  endif()
  if(TLLIB_BUILD_PYTHON_PROVIDER_BRIDGE OR SKBUILD)
    message(FATAL_ERROR "ThreadSanitizer mode is for native-only qualification")
  endif()
  add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
  add_link_options(-fsanitize=thread)
endif()

add_library(tllib_core INTERFACE)
add_library(tllib::core ALIAS tllib_core)
target_compile_features(tllib_core INTERFACE cxx_std_20)
target_include_directories(tllib_core INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
set_target_properties(tllib_core PROPERTIES EXPORT_NAME core)

# The compiled target owns the native entry points. Header-only consumers remain supported.
add_library(tllib_native STATIC
  src/build_info.cpp
  src/providers/invocation.cpp
  src/detail/state/situation.cpp)
add_library(tllib::tllib ALIAS tllib_native)
target_link_libraries(tllib_native PUBLIC tllib::core)
target_compile_definitions(tllib_native PRIVATE TLLIB_NATIVE_VERSION="${PROJECT_VERSION}")
set_target_properties(tllib_native PROPERTIES
  EXPORT_NAME tllib
  POSITION_INDEPENDENT_CODE ON
  CXX_EXTENSIONS OFF)
if(MSVC)
  target_compile_options(tllib_native PRIVATE /W4 /WX)
else()
  target_compile_options(tllib_native PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

include(cmake/M01Numerics.cmake)

install(TARGETS tllib_core tllib_native EXPORT tllibTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/tllib DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
# Native distributions carry their license; wheel metadata handles it under scikit-build.
if(NOT SKBUILD)
  install(FILES LICENSE NOTICE DESTINATION ${CMAKE_INSTALL_DATADIR}/tllib)
endif()
install(EXPORT tllibTargets NAMESPACE tllib:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tllib)
configure_package_config_file(cmake/tllibConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/tllibConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tllib)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/tllibConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/tllibConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/tllibConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tllib)

if(BUILD_TESTING)
  add_executable(tllib_array_view_test tests/array_view_test.cpp)
  target_link_libraries(tllib_array_view_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_array_view_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_array_view_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_array_view_test COMMAND tllib_array_view_test)
  find_package(Threads REQUIRED)
  add_executable(tllib_build_smoke tests/build_smoke.cpp)
  target_link_libraries(tllib_build_smoke PRIVATE tllib::tllib)
  target_compile_definitions(tllib_build_smoke PRIVATE EXPECTED_TLLIB_VERSION="${PROJECT_VERSION}")
  if(MSVC)
    target_compile_options(tllib_build_smoke PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_build_smoke PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_build_smoke COMMAND tllib_build_smoke)
  add_executable(tllib_core_identity_test tests/core_identity_test.cpp)
  target_link_libraries(tllib_core_identity_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_core_identity_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_core_identity_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_core_identity_test COMMAND tllib_core_identity_test)
  add_executable(tllib_shared_contracts_test tests/shared_contracts_test.cpp)
  target_link_libraries(tllib_shared_contracts_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_shared_contracts_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_shared_contracts_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_shared_contracts_test COMMAND tllib_shared_contracts_test)
  # Independent normative HC results, not the aggregate foundation smoke test.
  foreach(_hc IN ITEMS
      HC-FID-001 HC-FID-002 HC-FID-003 HC-SREF-001 HC-SREF-002 HC-SREF-003 HC-RCOL-001 HC-RCOL-002 HC-RCOL-003 HC-OPA-001 HC-OPA-002 HC-OPA-003 HC-ERR-001 HC-ERR-002 HC-ERR-003 HC-TRC-001 HC-TRC-002 HC-UNR-001 HC-UNR-002 HC-UNR-003 HC-ENV-001 HC-ENV-002 HC-ENV-003)
    add_test(NAME ${_hc} COMMAND tllib_shared_contracts_test ${_hc})
  endforeach()
  set(TLLIB_HC_SPECS_DIR "" CACHE PATH "Verified pinned specs checkout for HC-TRC-003")
  if(TLLIB_HC_SPECS_DIR)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/specs.lock.json" _hc_lock)
    string(JSON _hc_snapshot GET "${_hc_lock}" commit)
    execute_process(COMMAND git -C "${TLLIB_HC_SPECS_DIR}" rev-parse HEAD
      RESULT_VARIABLE _hc_git_result OUTPUT_VARIABLE _hc_commit OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(_hc_path "registry/math-contracts/TLC-FC-00-MASTER-005/contract.yaml")
    execute_process(COMMAND git -C "${TLLIB_HC_SPECS_DIR}" ls-files --error-unmatch -- "${_hc_path}"
      RESULT_VARIABLE _hc_tracked OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND git -C "${TLLIB_HC_SPECS_DIR}" status --porcelain --untracked-files=all -- "${_hc_path}"
      RESULT_VARIABLE _hc_status_result OUTPUT_VARIABLE _hc_changes OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT _hc_git_result EQUAL 0 OR NOT _hc_commit STREQUAL _hc_snapshot OR
       NOT _hc_tracked EQUAL 0 OR NOT _hc_status_result EQUAL 0 OR NOT _hc_changes STREQUAL "")
      message(FATAL_ERROR "HC-TRC-003 requires the exact pinned checkout and committed reference")
    endif()
    add_test(NAME HC-TRC-003 COMMAND tllib_shared_contracts_test HC-TRC-003 "${TLLIB_HC_SPECS_DIR}")
  endif()
  add_executable(tllib_message_preexistence_test tests/message_preexistence_test.cpp)
  target_link_libraries(tllib_message_preexistence_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_message_preexistence_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_message_preexistence_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_message_preexistence_test COMMAND tllib_message_preexistence_test)

  # CTest defaults to 1024 bytes of output for passing tests. Keep the eight
  # MESSAGE-002 proof markers and future grouped proof output intact.
  file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/CTestCustom.cmake"
    CONTENT "set(CTEST_CUSTOM_MAXIMUM_PASSED_TEST_OUTPUT_SIZE 65536)\n")

  # Evidence metadata is compiled into the actual proof executables, not supplied
  # by the decisions file or by the test runner at report time.
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/specs.lock.json" _evidence_lock)
  string(JSON _evidence_snapshot GET "${_evidence_lock}" commit)
  execute_process(COMMAND git -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse HEAD
    RESULT_VARIABLE _evidence_git_result OUTPUT_VARIABLE _evidence_commit
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process(COMMAND git -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse --show-toplevel
    RESULT_VARIABLE _evidence_root_result OUTPUT_VARIABLE _evidence_root
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(NOT _evidence_git_result EQUAL 0 OR NOT _evidence_root_result EQUAL 0 OR
     NOT _evidence_root STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(_evidence_commit "unavailable")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/specs.lock.json")
  function(tllib_acceptance_metadata target source)
    file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/${source}" _source_sha)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_compile_definitions(${target} PRIVATE
      TLLIB_EVIDENCE_COMMIT="${_evidence_commit}"
      TLLIB_EVIDENCE_SNAPSHOT="${_evidence_snapshot}"
      TLLIB_EVIDENCE_SOURCE="${source}"
      TLLIB_EVIDENCE_SOURCE_SHA256="${_source_sha}")
  endfunction()
  tllib_acceptance_metadata(tllib_shared_contracts_test tests/shared_contracts_test.cpp)
  tllib_acceptance_metadata(tllib_message_preexistence_test tests/message_preexistence_test.cpp)
  add_executable(tllib_runtime_provider_test tests/runtime_provider_test.cpp)
  target_link_libraries(tllib_runtime_provider_test PRIVATE tllib::tllib Threads::Threads)
  if(MSVC)
    target_compile_options(tllib_runtime_provider_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_runtime_provider_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_runtime_provider_test COMMAND tllib_runtime_provider_test)

  add_executable(tllib_result_ownership_test tests/result_ownership_test.cpp)
  target_link_libraries(tllib_result_ownership_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_result_ownership_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_result_ownership_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_result_ownership_test COMMAND tllib_result_ownership_test)

  add_executable(tllib_provider_registry_index_test tests/provider_registry_index_test.cpp)
  target_link_libraries(tllib_provider_registry_index_test PRIVATE tllib::core Threads::Threads)
  if(MSVC)
    target_compile_options(tllib_provider_registry_index_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_provider_registry_index_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  add_test(NAME tllib_provider_registry_index_test COMMAND tllib_provider_registry_index_test)

  add_executable(tllib_m01_lazy_numeric_errors_test tests/m01_lazy_numeric_errors_test.cpp)
  target_include_directories(tllib_m01_lazy_numeric_errors_test PRIVATE src)
  target_link_libraries(tllib_m01_lazy_numeric_errors_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_m01_lazy_numeric_errors_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_m01_lazy_numeric_errors_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  add_test(NAME tllib_m01_lazy_numeric_errors_test COMMAND tllib_m01_lazy_numeric_errors_test)
  foreach(_resource_test IN ITEMS resource_access_test resource_binding_test master_opaque_examination_test)
    add_executable(tllib_${_resource_test} tests/${_resource_test}.cpp)
    tllib_acceptance_metadata(tllib_${_resource_test} tests/${_resource_test}.cpp)
    target_link_libraries(tllib_${_resource_test} PRIVATE tllib::core Threads::Threads)
    if(MSVC)
      target_compile_options(tllib_${_resource_test} PRIVATE /W4 /WX /UNDEBUG)
    else()
      target_compile_options(tllib_${_resource_test} PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
    endif()
  endforeach()
  foreach(_case IN ITEMS rights_and_owner lease_lifetime_and_move aliases_and_independent concurrent_read_policy native_threads cancellation_and_deadline owner_destruction)
    add_test(NAME tllib_resource_access.${_case} COMMAND tllib_resource_access_test ${_case})
  endforeach()
  foreach(_case IN ITEMS explicit_selection aliases_and_expiration metadata_stream_and_cancellation native_views_and_aligned_rows negative_stride_and_mutability feature_dispatch_selection
      shared_reference_unavailable opaque_host_and_restricted_access strided_and_higher_rank_host shared_mutable_capabilities)
    add_test(NAME tllib_resource_binding.${_case} COMMAND tllib_resource_binding_test ${_case})
  endforeach()
  foreach(_id IN ITEMS 003 004 007 008 009 010 011 012 014)
    add_test(NAME tllib_master_opaque.${_id} COMMAND tllib_master_opaque_examination_test TLC-FC-00-MASTER-${_id})
  endforeach()
  # Source-integrity oracles require the actual locked checkout. No marker is
  # emitted for these nine cases in a source-only or wheel-only build.
  if(TLLIB_HC_SPECS_DIR)
    set(_master_integrity_source "tests/master_source_integrity.cmake")
    file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/${_master_integrity_source}" _master_integrity_sha)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/${_master_integrity_source}")
    add_test(NAME tllib_master_opaque.source_integrity COMMAND "${CMAKE_COMMAND}"
      "-DSPECS_DIR=${TLLIB_HC_SPECS_DIR}"
      "-DLOCKED_COMMIT=${_evidence_snapshot}"
      "-DTLLIB_COMMIT=${_evidence_commit}"
      "-DPROOF_SOURCE_SHA=${_master_integrity_sha}"
      "-DPROOF_EXECUTABLE=$<TARGET_FILE:tllib_master_opaque_examination_test>"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/${_master_integrity_source}")
  endif()

  foreach(_state_test IN ITEMS state_reference_test state_commit_test)
    add_executable(tllib_${_state_test} tests/${_state_test}.cpp)
    target_include_directories(tllib_${_state_test} PRIVATE src)
    target_link_libraries(tllib_${_state_test} PRIVATE tllib::tllib Threads::Threads)
    if(MSVC)
      target_compile_options(tllib_${_state_test} PRIVATE /W4 /WX /UNDEBUG)
    else()
      target_compile_options(tllib_${_state_test} PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
    endif()
    add_test(NAME tllib_${_state_test} COMMAND tllib_${_state_test})
  endforeach()

  add_subdirectory(tests/m01_structures)
  tllib_acceptance_metadata(m01_state_test tests/m01_structures/state_test.cpp)
  tllib_acceptance_metadata(m01_representations_test tests/m01_structures/representations_test.cpp)
  tllib_acceptance_metadata(m01_composition_temporal_test tests/m01_structures/composition_temporal_test.cpp)
  tllib_acceptance_metadata(m01_domain_test tests/m01_structures/domain_test.cpp)
  tllib_acceptance_metadata(m01_model_test tests/m01_structures/model_test.cpp)
  tllib_acceptance_metadata(m01_boundary_test tests/m01_structures/boundary_test.cpp)
  tllib_acceptance_metadata(tllib_m01_reset_predicate_test tests/m01_reset_predicate_test.cpp)
  tllib_acceptance_metadata(tllib_m01_local_numeric_test tests/m01_local_numeric_test.cpp)
  add_executable(tllib_m01_values_matrix_test tests/m01_values_matrix_test.cpp)
  target_link_libraries(tllib_m01_values_matrix_test PRIVATE tllib::tllib)
  tllib_acceptance_metadata(tllib_m01_values_matrix_test tests/m01_values_matrix_test.cpp)
  if(MSVC)
    target_compile_options(tllib_m01_values_matrix_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_m01_values_matrix_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  add_test(NAME m01_values_matrix COMMAND tllib_m01_values_matrix_test)
  if(TLLIB_HC_SPECS_DIR)
    # Active IR/selector match handoff fingerprints. Historical comparison blobs
    # use the immutable locked Git tree (handoff fingerprints differ; see integration-reservations.md).
    foreach(_values_entry IN ITEMS
        "registry/ir/TLC-FC-09-VALUES-018/ir.yaml|12d2cf81fe9db2856bb0b336242744461b02479b"
        "ir/TLC-FC-09-VALUES-018/active-ir.yaml|7259b94ed33490ff62a59d9a0776a3c13d791360"
        "ir/TLC-FC-09-VALUES-018/ir-functional.candidate.json|0c3dd7852d24b34fe3e1e4dcccaa915a4af312e6"
        "ir/TLC-FC-09-VALUES-018/ir-semantic.candidate.json|337cf1decc9b93e17c4c62088b424ab6635f189d")
      string(REPLACE "|" ";" _values_pair "${_values_entry}")
      list(GET _values_pair 0 _values_path)
      list(GET _values_pair 1 _values_hash)
      execute_process(COMMAND git -C "${TLLIB_HC_SPECS_DIR}" hash-object --no-filters "${_values_path}"
        RESULT_VARIABLE _values_rc OUTPUT_VARIABLE _values_actual OUTPUT_STRIP_TRAILING_WHITESPACE)
      if(NOT _values_rc EQUAL 0 OR NOT _values_actual STREQUAL _values_hash)
        message(FATAL_ERROR "VALUES-018 active or historical source mismatch: ${_values_path}")
      endif()
    endforeach()
    file(READ "${TLLIB_HC_SPECS_DIR}/ir/TLC-FC-09-VALUES-018/active-ir.yaml" _values_selector)
    if(NOT _values_selector MATCHES "active_artifact: registry/ir/TLC-FC-09-VALUES-018/ir.yaml" OR
       NOT _values_selector MATCHES "historical_comparison_only")
      message(FATAL_ERROR "VALUES-018 active authority not preserved")
    endif()
    target_compile_definitions(tllib_m01_values_matrix_test PRIVATE TLLIB_M01_VALUES_ACTIVE_IR_VERIFIED)
  endif()

  # Existing tests use assert. Keep those checks enabled in Release, only for test targets.
  foreach(_target IN ITEMS tllib_array_view_test tllib_build_smoke tllib_core_identity_test
      tllib_shared_contracts_test tllib_message_preexistence_test tllib_runtime_provider_test tllib_result_ownership_test)
    if(MSVC)
      target_compile_options(${_target} PRIVATE /UNDEBUG)
    else()
      target_compile_options(${_target} PRIVATE -UNDEBUG)
    endif()
  endforeach()
endif()

# One extension: existing CPython adapters and nanobind share the same native handles.
option(TLLIB_BUILD_PYTHON_PROVIDER_BRIDGE "Build opt-in Python provider adapter" OFF)
if(TLLIB_BUILD_PYTHON_PROVIDER_BRIDGE)
  option(TLLIB_PYTHON_STABLE_ABI "Experimental CPython 3.12+ stable ABI bridge" OFF)
  if(TLLIB_PYTHON_STABLE_ABI)
    find_package(Python 3.12...<3.15 REQUIRED COMPONENTS Interpreter Development.Module Development.SABIModule)
    if(NOT Python_VERSION_MAJOR EQUAL 3 OR NOT Python_VERSION_MINOR EQUAL 12)
      message(FATAL_ERROR "Build the experimental abi3 wheel with CPython 3.12")
    endif()
    if(SKBUILD AND NOT SKBUILD_SABI_COMPONENT STREQUAL "Development.SABIModule")
      message(FATAL_ERROR "Stable ABI packaging requires wheel.py-api=cp312")
    endif()
  else()
    find_package(Python 3.11...<3.15 REQUIRED COMPONENTS Interpreter Development.Module)
    if(SKBUILD AND SKBUILD_SABI_COMPONENT)
      message(FATAL_ERROR "Stable ABI wheel tag requires TLLIB_PYTHON_STABLE_ABI=ON")
    endif()
  endif()
  execute_process(COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
    OUTPUT_VARIABLE _nanobind_dir OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
  find_package(nanobind 2.15.0 EXACT CONFIG REQUIRED PATHS "${_nanobind_dir}" NO_DEFAULT_PATH)
  if(TLLIB_PYTHON_STABLE_ABI)
    nanobind_add_module(_native STABLE_ABI bindings/python/native/provider_bridge.cpp)
    target_compile_definitions(_native PRIVATE Py_LIMITED_API=0x030C0000)
    target_link_libraries(_native PRIVATE Python::SABIModule)
  else()
    nanobind_add_module(_native bindings/python/native/provider_bridge.cpp)
  endif()
  target_link_libraries(_native PRIVATE tllib::tllib)
  target_compile_features(_native PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(_native PRIVATE /W4 /WX)
  else()
    target_compile_options(_native PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  set_target_properties(_native PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib/$<0:>"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib/$<0:>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib/$<0:>")
  install(TARGETS _native LIBRARY DESTINATION tllib RUNTIME DESTINATION tllib)
  if(NOT SKBUILD)
    install(FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/__init__.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/__main__.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/__init__.pyi"
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/py.typed"
      DESTINATION tllib)
  endif()
  file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib")
  foreach(_file IN ITEMS __init__.py __main__.py __init__.pyi py.typed)
    configure_file(
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/${_file}"
      "${CMAKE_CURRENT_BINARY_DIR}/python/tllib/${_file}" COPYONLY)
  endforeach()
  if(BUILD_TESTING)
    add_executable(tllib_identity_parity_cli tests/parity/identity_cli.cpp)
    target_link_libraries(tllib_identity_parity_cli PRIVATE tllib::tllib)
    if(MSVC)
      target_compile_options(tllib_identity_parity_cli PRIVATE /W4 /WX)
    else()
      target_compile_options(tllib_identity_parity_cli PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME tllib_python_identity_parity
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_parity.py" -v)
    set_tests_properties(tllib_python_identity_parity PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python;TLLIB_PARITY_EXECUTABLE=$<TARGET_FILE:tllib_identity_parity_cli>;TLLIB_PARITY_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/tests/parity/manifest.json")
    add_test(NAME tllib_python_provider_bridge
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python"
        -p "test_provider_bridge.py" -v)
    set_tests_properties(tllib_python_provider_bridge PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python")

    add_test(NAME tllib_python_m01_health
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_m01_health.py" -v)
    set_tests_properties(tllib_python_m01_health PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python;TLLIB_M01_HEALTH_CLI=$<TARGET_FILE:tllib_m01_health_cli>")

    add_test(NAME tllib_python_m01_profile_resistance
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_m01_profile_resistance.py" -v)
    set_tests_properties(tllib_python_m01_profile_resistance PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python")

    add_test(NAME tllib_python_scientific_records
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_scientific_records.py" -v)
    set_tests_properties(tllib_python_scientific_records PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python")

    set(_model_proof_source "tests/python/test_m01_models.py")
    file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/${_model_proof_source}" _model_proof_sha)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/${_model_proof_source}")
    add_test(NAME m01_python_model_transport
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_m01_models.py" -v)
    set_tests_properties(m01_python_model_transport PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python;TLLIB_MODEL_PROOF_METADATA=${_model_proof_source}|${_evidence_commit}|${_evidence_snapshot}|${_model_proof_sha}")

    add_test(NAME tllib_python_m01_runtime
      COMMAND "${Python_EXECUTABLE}" -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python" -p "test_m01_runtime.py" -v)
    set_tests_properties(tllib_python_m01_runtime PROPERTIES
      ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python")

    # Integration-only build of the same bridge source; never install this target.
    # A separate Python process loads only this _native, not both extensions.
    if(NOT SKBUILD)
      nanobind_add_module(tllib_native_consumer_test bindings/python/native/provider_bridge.cpp)
      target_compile_definitions(tllib_native_consumer_test PRIVATE TLLIB_TEST_NATIVE_CONSUMER=1)
      target_include_directories(tllib_native_consumer_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests/parity")
      target_link_libraries(tllib_native_consumer_test PRIVATE tllib::tllib Threads::Threads)
      target_compile_features(tllib_native_consumer_test PRIVATE cxx_std_20)
      if(MSVC)
        target_compile_options(tllib_native_consumer_test PRIVATE /W4 /WX)
      else()
        target_compile_options(tllib_native_consumer_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
      endif()
      set_target_properties(tllib_native_consumer_test PROPERTIES
        OUTPUT_NAME "_native"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib/$<0:>"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib/$<0:>"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib/$<0:>")
      file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib")
      foreach(_file IN ITEMS __init__.py __main__.py __init__.pyi py.typed)
        configure_file(
          "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/${_file}"
          "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib/${_file}" COPYONLY)
      endforeach()
      add_test(NAME tllib_python_native_consumer
        COMMAND "${Python_EXECUTABLE}" -m unittest discover
          -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/python"
          -p "_native_consumer_integration.py" -v)
      set_tests_properties(tllib_python_native_consumer PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python-integration"
        TIMEOUT 60)
    endif()
  endif()
endif()

# M01 #344: independent examination foundation tests, no scientific coverage claim.
if(BUILD_TESTING)
  add_executable(tllib_examination_foundation_test tests/examination_foundation_test.cpp)
  target_link_libraries(tllib_examination_foundation_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_examination_foundation_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_examination_foundation_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS mode_inspect mode_forbidden mode_requested mode_invalid strict_order unordered integral_exact)
    add_test(NAME PC29-${case} COMMAND tllib_examination_foundation_test ${case})
  endforeach()
endif()

# DEV 4 uses the private PC12 arithmetic supplied by DEV 2.
target_sources(tllib_native PRIVATE src/domains/reproduction.cpp)

if(BUILD_TESTING)
  add_executable(tllib_qualified_examination_test tests/qualified_examination_test.cpp)
  tllib_acceptance_metadata(tllib_qualified_examination_test tests/qualified_examination_test.cpp)
  target_link_libraries(tllib_qualified_examination_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_qualified_examination_test PRIVATE /UNDEBUG)
  else()
    target_compile_options(tllib_qualified_examination_test PRIVATE -UNDEBUG)
  endif()
  add_test(NAME DEV4-PC29-qualified COMMAND tllib_qualified_examination_test)

  add_executable(tllib_situated_examination_test tests/situated_examination_test.cpp)
  target_link_libraries(tllib_situated_examination_test PRIVATE tllib::tllib)
  if(MSVC)
    target_compile_options(tllib_situated_examination_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_situated_examination_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  add_test(NAME m01_situated_examination COMMAND tllib_situated_examination_test)
endif()

# M01 DEV 4: local scientific consumers. Acceptance qualification requires integration.
if(BUILD_TESTING)
  add_executable(tllib_scientific_predicates_test tests/scientific_predicates_test.cpp)
  tllib_acceptance_metadata(tllib_scientific_predicates_test tests/scientific_predicates_test.cpp)
  target_link_libraries(tllib_scientific_predicates_test PRIVATE tllib::tllib)
  if(MSVC)
    target_compile_options(tllib_scientific_predicates_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_scientific_predicates_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS FAIR-017-A01 FAIR-017-A02 ROB034-A01 ROB034-A02 ROB034-A03-interface unordered GP022-A01 GP023-A01 GP024-A01 GP024-refusals)
    add_test(NAME DEV4-${case} COMMAND tllib_scientific_predicates_test ${case})
  endforeach()
endif()

if(BUILD_TESTING)
  add_executable(tllib_contextual_examination_test tests/contextual_examination_test.cpp)
  tllib_acceptance_metadata(tllib_contextual_examination_test tests/contextual_examination_test.cpp)
  target_link_libraries(tllib_contextual_examination_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_contextual_examination_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_contextual_examination_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS inspection forbidden false_and_true unavailable_and_error scope evidence_kinds value_provenance)
    add_test(NAME PC29-context-${case} COMMAND tllib_contextual_examination_test ${case})
  endforeach()
endif()

if(BUILD_TESTING)
  add_executable(tllib_scientific_boundaries_test tests/scientific_boundaries_test.cpp)
  tllib_acceptance_metadata(tllib_scientific_boundaries_test tests/scientific_boundaries_test.cpp)
  target_link_libraries(tllib_scientific_boundaries_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_scientific_boundaries_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_scientific_boundaries_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS 17-CASCADE-TRANSMISSION-039 17-CASCADE-TRANSMISSION-040 17-CASCADE-TRANSMISSION-041 17-CASCADE-TRANSMISSION-042 17-CASCADE-TRANSMISSION-043 17-CASCADE-TRANSMISSION-044 17-CASCADE-TRANSMISSION-064 21-FAIRNESS-018 29-GENERATIONAL-PROPAGATION-028 30-EXPANSION-029 31-INSTITUTIONALIZATION-037 32-DRIFT-AND-CORRECTION-018 35-FIDELITY-TO-INVARIANT-CORE-018)
    add_test(NAME DEV4-boundary-${case} COMMAND tllib_scientific_boundaries_test ${case})
  endforeach()
endif()

if(BUILD_TESTING)
  add_executable(tllib_theorem_structural_test tests/theorem_structural_test.cpp)
  tllib_acceptance_metadata(tllib_theorem_structural_test tests/theorem_structural_test.cpp)
  if(TLLIB_HC_SPECS_DIR)
    target_compile_definitions(tllib_theorem_structural_test PRIVATE
      TLLIB_M01_SPEC_ROOT="${TLLIB_HC_SPECS_DIR}")
  endif()
  target_link_libraries(tllib_theorem_structural_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_theorem_structural_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_theorem_structural_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS 001 002 003 004 005 006 007 008 009)
    add_test(NAME DEV4-theorem-${case} COMMAND tllib_theorem_structural_test ${case})
  endforeach()
endif()

if(BUILD_TESTING)
  add_executable(tllib_invariant_dimension_structural_test tests/invariant_dimension_structural_test.cpp)
  tllib_acceptance_metadata(tllib_invariant_dimension_structural_test tests/invariant_dimension_structural_test.cpp)
  if(TLLIB_HC_SPECS_DIR)
    target_compile_definitions(tllib_invariant_dimension_structural_test PRIVATE
      TLLIB_M01_SPEC_ROOT="${TLLIB_HC_SPECS_DIR}")
  endif()
  target_link_libraries(tllib_invariant_dimension_structural_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_invariant_dimension_structural_test PRIVATE /W4 /WX /UNDEBUG)
  else()
    target_compile_options(tllib_invariant_dimension_structural_test PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
  endif()
  foreach(case IN ITEMS 001 002 003 004 005 007 008 010 huit002 huit005)
    add_test(NAME DEV4-structural-${case} COMMAND tllib_invariant_dimension_structural_test ${case})
  endforeach()
endif()
