# Independent locked source fixture hashes. Raw Git blobs were checked against
# the tree of tllib-specs 8d45656a9384c437bc972e0414735e2b689617c2 before
# calculating these SHA-256 values. Only text checkout CRLF is normalized.
set(_m01_pinned_artifacts
  "registry/math-contracts/TLC-FC-02-COMMUNITY-003/contract.yaml|8215c4d7734b6e548e9f6b4225098e67ac5829329a26eefb7daac9f2a5e6868d"
  "registry/ir/TLC-FC-02-COMMUNITY-003/ir.yaml|96bf66cdcbe0cf24fd034c7f6426fd1d1fed3fc9e5d05f9be3a0accbd6322b8f"
  "registry/optimized-ir/community/TLC-FC-02-COMMUNITY-003/ir.yaml|183aee99720c0f06dc960599679be757d8b63e00fbd202a593761010996ad667"
  "registry/algorithms/community/TLC-FC-02-COMMUNITY-003/algorithm.yaml|5ec55b14e52a0ebf0ae94de2b72ad63777e58def3368e33eb3dbd18d7dab8ef2"
  "registry/test-plans/TLC-FC-02-COMMUNITY-003/test-plan.yaml|bbb12d40f7e5ed999ef4aaa348f33aac21964bb8415380d469917b1db128ebee"
  "registry/oracles/community/TLC-FC-02-COMMUNITY-003/oracle.yaml|923d6df5895c53c44093ba33b8fd9302a8b1d76c074bfa802aa5aa2956a82701"
  "ir/TLC-FC-02-COMMUNITY-003/ir.candidate.json|d92eaebaf5ced6ff0c27fe8fcffa5fce30bef938a1ce48a79bc1d06ad4be9487"
  "registry/math-contracts/TLC-FC-02-COMMUNITY-004/contract.yaml|227e7f853c08b722afa2af3a13556cad1c243fce4c8942ea4f1ecf9a0cf9c0dc"
  "registry/ir/TLC-FC-02-COMMUNITY-004/ir.yaml|ca6c273e4802137bb75db2cc212b55c7ba05c10651909989469fbcd0647e903e"
  "registry/optimized-ir/community/TLC-FC-02-COMMUNITY-004/ir.yaml|206678731de6adc58cf83c7a9ebe059e0d139d48c3973d40068d9de2fb51aaea"
  "registry/algorithms/community/TLC-FC-02-COMMUNITY-004/algorithm.yaml|e3a2fe592939078496b4f42cf31dba9c4c01e5600742a4edfd09240abf503da8"
  "registry/test-plans/TLC-FC-02-COMMUNITY-004/test-plan.yaml|d2fc9e0254d4c6315e426bc0579e8e934c1e2259048351676ac176177fb035b4"
  "registry/oracles/community/TLC-FC-02-COMMUNITY-004/oracle.yaml|f2cd720baef0118ad6c1ecf41a35a9207842ba19e44c74489570b8c1bfcc1a43"
  "ir/TLC-FC-02-COMMUNITY-004/ir.candidate.json|32fc9ff5ac92899c5f1036e0f4f6b8863dd413ed59b45b96cf24790f32127a5c"
  "registry/math-contracts/TLC-FC-12-COMPETENCIES-004/contract.yaml|cc97d79c8fa13a9a5f5848861cb86f4895443341a6474b4b23c208fd1656262b"
  "registry/ir/TLC-FC-12-COMPETENCIES-004/ir.yaml|a219cd915cff16739b8e9b3eb3e0c507383246890505ad797831447875cf1ec4"
  "registry/optimized-ir/competencies/TLC-FC-12-COMPETENCIES-004/ir.yaml|4c8d12ac2b3aa580f91f6e4b5d70ede923151d55b71b31460ad60a31a62b8f7b"
  "registry/algorithms/competencies/TLC-FC-12-COMPETENCIES-004/algorithm.yaml|c36bb5bf0547434a04f5f28e9651c835168b9d439692c2049ebad9445af419e6"
  "registry/test-plans/TLC-FC-12-COMPETENCIES-004/test-plan.yaml|9f0b3b63a67106f53c36868dae7fc2a6898e69b26574d0e92b3371e0fa21796a"
  "registry/oracles/competencies/TLC-FC-12-COMPETENCIES-004/oracle.yaml|55160d46e352d4121435c9bd78349eaadd0ae4a48631b04b0ec61f6e06476ca8"
  "registry/math-contracts/TLC-FC-12-COMPETENCIES-005/contract.yaml|c2bd604048ba4b9e21d82baa63a869c1dfba79cca8c74706c7f719ff8c61aaf4"
  "registry/ir/TLC-FC-12-COMPETENCIES-005/ir.yaml|e92e5b8241cfb754eb53f9c479ce8dd514e5ca7ef6748fa45eabdd315d75009c"
  "registry/optimized-ir/competencies/TLC-FC-12-COMPETENCIES-005/ir.yaml|908912afa689aed08601305097d625c27803203982b9816a1866e03b3358e807"
  "registry/algorithms/competencies/TLC-FC-12-COMPETENCIES-005/algorithm.yaml|65f7b29920cd42fc072c8bc7079b635ed3f53c9a606c60a320dd95303ea9999c"
  "registry/test-plans/TLC-FC-12-COMPETENCIES-005/test-plan.yaml|9e679e3b01e593debe82c50502dd61fbb34c2672a26f02e1ecc50d733d5a5f3d"
  "registry/oracles/competencies/TLC-FC-12-COMPETENCIES-005/oracle.yaml|e95d7c547237bf2d1bc2a386e042aa28945917ef4cba8d209270adcb80226880"
  "registry/math-contracts/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/contract.yaml|062ce15458d3364fbe5830422d76ce9bdc66c58480f14793bbc7c19a116e0951"
  "ir/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/ir.prototype.json|510d954cc20596b99919a65608ccc93825a910e731ed9ff893edbbae4e51ef02"
  "registry/optimized-ir/huit-dimensions/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/ir.yaml|0037b662869a12d254751099f0efd4ec1a160c4014fe9b04afc3c6554f1ad48f"
  "registry/algorithms/huit-dimensions/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/algorithm.yaml|0f98d298343f407fdf934c543500c6a6c9cdf90368db843e528ddac8c89dfc2a"
  "ir/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/test-plan.yaml|0afae7ce4615543a320988de29d83c2d854e087fd96cdbc318ec6caf3578f616"
  "registry/oracles/huit-dimensions/TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006/oracle.yaml|73c284063ecd304e1dbca33bb199283873ac3d8e3559774ced917fa2a3397b1c"
  "registry/math-contracts/TLC-FC-04-INVARIANTS-006/contract.yaml|1ceeebecdb6b36d462bfc889b512156de59941991d7f888d20547eba82112d72"
  "ir/TLC-FC-04-INVARIANTS-006/ir.prototype.json|84c3bd63266ca8be41f45d72cde2d775e09c5723416986308d44a6569111dbc3"
  "registry/optimized-ir/invariants/TLC-FC-04-INVARIANTS-006/ir.yaml|f7f2a612664cfd0660a0c425cdb7193004fc8c6253c59deabc7c6eed45b39edb"
  "registry/algorithms/invariants/TLC-FC-04-INVARIANTS-006/algorithm.yaml|69c607fff68947a3a3529ffff07ee05ba6c68fa109662b5489e11937914cff3e"
  "ir/TLC-FC-04-INVARIANTS-006/test-plan.yaml|bb486539fd617cb74fbc69641e633515af1b2c6a8a3b46597117694d77d41913"
  "registry/oracles/invariants/TLC-FC-04-INVARIANTS-006/oracle.yaml|e44dd57fabbd0d41641894502e23d236845b1ed55b33b64ab781bc1be959ad5c"
)

# Optional native fixture support; does not change qualification decisions.
if(TLLIB_HC_SPECS_DIR)
  foreach(_m01_entry IN LISTS _m01_pinned_artifacts)
    string(REPLACE "|" ";" _m01_pair "${_m01_entry}")
    list(GET _m01_pair 0 _m01_path)
    list(GET _m01_pair 1 _m01_expected)
    set(_m01_file "${TLLIB_HC_SPECS_DIR}/${_m01_path}")
    file(SHA256 "${_m01_file}" _m01_actual)
    if(NOT _m01_actual STREQUAL _m01_expected)
      file(READ "${_m01_file}" _m01_text)
      string(REPLACE "\r\n" "\n" _m01_text "${_m01_text}")
      string(SHA256 _m01_actual "${_m01_text}")
    endif()
    if(NOT _m01_actual STREQUAL _m01_expected)
      message(FATAL_ERROR "M01 native artifact fixture differs from locked specs: ${_m01_path}")
    endif()
  endforeach()
  file(TO_CMAKE_PATH "${TLLIB_HC_SPECS_DIR}" _m01_root)
  get_filename_component(_m01_root "${_m01_root}" ABSOLUTE)
  foreach(_m01_target IN ITEMS m01_model_test m01_boundary_test)
    target_compile_definitions(${_m01_target} PRIVATE TLLIB_M01_SPEC_ROOT="${_m01_root}")
  endforeach()
endif()
