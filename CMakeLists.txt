cmake_minimum_required(VERSION 3.27)
project(tllib VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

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
  add_executable(tllib_message_preexistence_test tests/message_preexistence_test.cpp)
  target_link_libraries(tllib_message_preexistence_test PRIVATE tllib::core)
  if(MSVC)
    target_compile_options(tllib_message_preexistence_test PRIVATE /W4 /WX)
  else()
    target_compile_options(tllib_message_preexistence_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME tllib_message_preexistence_test COMMAND tllib_message_preexistence_test)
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
  find_package(Python 3.12...<3.13 REQUIRED COMPONENTS Interpreter Development.Module)
  execute_process(COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
    OUTPUT_VARIABLE _nanobind_dir OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
  find_package(nanobind 2.15.0 EXACT CONFIG REQUIRED PATHS "${_nanobind_dir}" NO_DEFAULT_PATH)
  nanobind_add_module(_native bindings/python/native/provider_bridge.cpp)
  target_link_libraries(_native PRIVATE tllib::tllib)
  target_compile_features(_native PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(_native PRIVATE /W4 /WX)
  else()
    target_compile_options(_native PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  set_target_properties(_native PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib")
  install(TARGETS _native LIBRARY DESTINATION tllib RUNTIME DESTINATION tllib)
  if(NOT SKBUILD)
    install(FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/__init__.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/__init__.pyi"
      "${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/tllib/py.typed"
      DESTINATION tllib)
  endif()
  file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tllib")
  foreach(_file IN ITEMS __init__.py __init__.pyi py.typed)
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
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib")
      file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python-integration/tllib")
      foreach(_file IN ITEMS __init__.py __init__.pyi py.typed)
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
