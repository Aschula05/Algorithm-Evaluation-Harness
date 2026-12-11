# Black-box CLI smoke test invoked via CTest
execute_process(
  COMMAND "${AEH_BIN}"
  INPUT_FILE "${INPUT}"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
)

if(NOT rc EQUAL EXPECT_RC)
  message(FATAL_ERROR "Expected exit code ${EXPECT_RC}, got ${rc}. stderr: ${err}")
endif()

if(DEFINED EXPECT_OUT AND NOT out STREQUAL EXPECT_OUT)
  message(FATAL_ERROR "Expected stdout '${EXPECT_OUT}', got '${out}'")
endif()

if(DEFINED EXPECT_ERR_REGEX AND NOT err MATCHES "${EXPECT_ERR_REGEX}")
  message(FATAL_ERROR "Expected stderr matching '${EXPECT_ERR_REGEX}', got '${err}'")
endif()
