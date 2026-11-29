# FS-01B: verify the linked, unstripped preview executable has no mover or
# writable journal definitions. GNU nm and llvm-nm support --defined-only.
if(NOT DEFINED NM OR NOT EXISTS "${NM}" OR NOT EXISTS "${BINARY}")
  message(FATAL_ERROR "preview binary boundary: missing nm or executable")
endif()
execute_process(COMMAND "${NM}" --defined-only "${BINARY}"
  RESULT_VARIABLE rc OUTPUT_VARIABLE symbols ERROR_VARIABLE diagnostic)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "preview binary boundary: nm failed: ${diagnostic}")
endif()
# Require a real symbol table with the expected entry point.
if(NOT symbols MATCHES "[ \t]main(\n|$)")
  message(FATAL_ERROR "preview binary boundary: main symbol missing")
endif()
if(symbols MATCHES "[ \t](move_file[a-zA-Z0-9_.]*|journal_[a-zA-Z0-9_.]+|fc_test_(mover|journal)_[a-zA-Z0-9_.]+)(\n|$)")
  message(FATAL_ERROR "preview binary boundary: forbidden mover/journal symbol")
endif()
message(STATUS "preview binary boundary: mover/journal definitions absent")
