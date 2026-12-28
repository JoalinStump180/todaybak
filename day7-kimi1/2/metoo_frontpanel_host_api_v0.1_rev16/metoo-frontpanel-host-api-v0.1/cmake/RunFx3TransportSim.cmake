foreach(required IVERILOG VVP RTL_DIR ADAPTER_RTL TESTBENCH WORKDIR)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "RunFx3TransportSim: missing ${required}")
    endif()
endforeach()

file(MAKE_DIRECTORY "${WORKDIR}")

set(compile_command "${IVERILOG}")
if(DEFINED IVL_BASE AND NOT IVL_BASE STREQUAL "")
    list(APPEND compile_command -B "${IVL_BASE}")
endif()
list(APPEND compile_command
    -g2005
    -Wall
    -s metoo_fx3_transport_tb
    -o "${WORKDIR}/metoo_fx3_transport.vvp"
    "${ADAPTER_RTL}"
    "${TESTBENCH}"
)
# List the required Stage 7.1 modules explicitly. The transport integration
# does not depend on either optional CPG source file.
foreach(module
    okCore
    okWireIn
    okWireOut
    okTriggerIn
    okTriggerOut
    okPipeIn
    okPipeOut
    okBTPipeIn
    okBTPipeOut
    okRegisterBridge
    okWireOR
)
    list(APPEND compile_command "${RTL_DIR}/${module}.v")
endforeach()

execute_process(
    COMMAND ${compile_command}
    RESULT_VARIABLE compile_result
)
if(NOT compile_result EQUAL 0)
    message(FATAL_ERROR "FX3 transport RTL compilation failed: ${compile_result}")
endif()

execute_process(
    COMMAND "${VVP}" "${WORKDIR}/metoo_fx3_transport.vvp"
    RESULT_VARIABLE simulation_result
)
if(NOT simulation_result EQUAL 0)
    message(FATAL_ERROR "FX3 transport/okCore integration failed: ${simulation_result}")
endif()
