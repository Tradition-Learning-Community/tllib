# Source-integrity oracles: exercise the native adapters and require the exact
# locked scientific checkout to remain unchanged before and after the exercise.
# The separate pinned-specs workflow also verifies the whole handoff/catalog.
cmake_minimum_required(VERSION 3.20)
foreach(_arg IN ITEMS SPECS_DIR LOCKED_COMMIT TLLIB_COMMIT PROOF_SOURCE_SHA PROOF_EXECUTABLE)
  if(NOT DEFINED ${_arg} OR "${${_arg}}" STREQUAL "")
    message(FATAL_ERROR "Missing source-integrity argument: ${_arg}")
  endif()
endforeach()

function(verify_checkout)
  file(REAL_PATH "${SPECS_DIR}" _root)
  execute_process(COMMAND git -C "${_root}" rev-parse --show-toplevel
    RESULT_VARIABLE _root_rc OUTPUT_VARIABLE _actual_root OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND git -C "${_root}" rev-parse HEAD
    RESULT_VARIABLE _head_rc OUTPUT_VARIABLE _head OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND git -C "${_root}" status --porcelain --untracked-files=all
    RESULT_VARIABLE _status_rc OUTPUT_VARIABLE _changes OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT _root_rc EQUAL 0 OR NOT _head_rc EQUAL 0 OR NOT _status_rc EQUAL 0 OR
     NOT _actual_root STREQUAL _root OR NOT _head STREQUAL LOCKED_COMMIT OR
     NOT _changes STREQUAL "")
    message(FATAL_ERROR "Source-integrity oracle requires an unmodified exact locked checkout")
  endif()
  # Direct object comparison protects the source documents even when the index
  # reports an unchanged file. The broader tree cleanliness check above covers
  # the remaining source artifacts without interpreting scientific content.
  foreach(_id IN ITEMS 003 004 007 008 009 010 011 012 014)
    set(_fid "TLC-FC-00-MASTER-${_id}")
    foreach(_path IN ITEMS
        "handoff/features/${_fid}/README.md"
        "handoff/features/${_fid}/manifest.json"
        "handoff/features/${_fid}/traceability.json"
        "handoff/features/${_fid}/contract.json"
        "handoff/features/${_fid}/acceptance.json"
        "registry/domain-finalization/master/module-specification.yaml"
        "ir/${_fid}/ir.candidate.json"
        "registry/oracles/master/${_fid}/oracle.yaml"
        "registry/optimized-ir/master/${_fid}/ir.yaml"
        "registry/algorithms/master/${_fid}/algorithm.yaml"
        "registry/math-contracts/${_fid}/contract.yaml"
        "registry/ir/${_fid}/ir.yaml"
        "registry/test-plans/${_fid}/test-plan.yaml")
      if(NOT EXISTS "${_root}/${_path}" OR IS_SYMLINK "${_root}/${_path}")
        message(FATAL_ERROR "Missing or unsafe source artifact: ${_path}")
      endif()
      execute_process(COMMAND git -C "${_root}" rev-parse "HEAD:${_path}"
        RESULT_VARIABLE _expected_rc OUTPUT_VARIABLE _expected OUTPUT_STRIP_TRAILING_WHITESPACE)
      execute_process(COMMAND git -C "${_root}" hash-object --no-filters "${_path}"
        RESULT_VARIABLE _actual_rc OUTPUT_VARIABLE _actual OUTPUT_STRIP_TRAILING_WHITESPACE)
      if(NOT _expected_rc EQUAL 0 OR NOT _actual_rc EQUAL 0 OR NOT _actual STREQUAL _expected)
        message(FATAL_ERROR "Modified source artifact: ${_path}")
      endif()
    endforeach()
  endforeach()
endfunction()

verify_checkout()
execute_process(COMMAND "${PROOF_EXECUTABLE}" RESULT_VARIABLE _native_rc)
if(NOT _native_rc EQUAL 0)
  message(FATAL_ERROR "Native MASTER oracle exercise failed: ${_native_rc}")
endif()
verify_checkout()
file(SHA256 "${CMAKE_CURRENT_LIST_FILE}" _actual_proof_sha)
if(NOT _actual_proof_sha STREQUAL PROOF_SOURCE_SHA)
  message(FATAL_ERROR "Source-integrity proof script changed after configuration")
endif()
# Emit the individual IDs only after both source checks and the native test pass.
foreach(_id IN ITEMS 003-A09 004-A09 007-A08 008-A08 009-A08 010-A09 011-A08 012-A09 014-A09)
  execute_process(COMMAND "${CMAKE_COMMAND}" -E echo
    "TLLIB_ACCEPTANCE_V1|MASTER-${_id}|tllib_master_opaque.source_integrity|tests/master_source_integrity.cmake|${TLLIB_COMMIT}|${LOCKED_COMMIT}|${PROOF_SOURCE_SHA}")
endforeach()
