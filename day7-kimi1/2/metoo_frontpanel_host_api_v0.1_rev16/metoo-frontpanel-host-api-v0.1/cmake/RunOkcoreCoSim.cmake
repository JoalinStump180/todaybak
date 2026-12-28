foreach(required GENERATOR IVERILOG VVP RTL_DIR TESTBENCH WORKDIR)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "RunOkcoreCoSim: missing ${required}")
    endif()
endforeach()

file(MAKE_DIRECTORY "${WORKDIR}")

execute_process(
    COMMAND "${GENERATOR}" "${WORKDIR}/commands.vec"
    RESULT_VARIABLE generator_result
)
if(NOT generator_result EQUAL 0)
    message(FATAL_ERROR "C++ vector generator failed: ${generator_result}")
endif()

set(compile_command "${IVERILOG}")
if(DEFINED IVL_BASE AND NOT IVL_BASE STREQUAL "")
    list(APPEND compile_command -B "${IVL_BASE}")
endif()
list(APPEND compile_command
    -g2005-sv
    -s okcore_co_sim_tb
    -o "${WORKDIR}/okcore_co_sim.vvp"
)
file(GLOB rtl_sources "${RTL_DIR}/*.v")
list(APPEND compile_command ${rtl_sources} "${TESTBENCH}")

execute_process(
    COMMAND ${compile_command}
    RESULT_VARIABLE compile_result
)
if(NOT compile_result EQUAL 0)
    message(FATAL_ERROR "Icarus Verilog compilation failed: ${compile_result}")
endif()

execute_process(
    COMMAND "${VVP}" "${WORKDIR}/okcore_co_sim.vvp"
            "+VECTORS=${WORKDIR}/commands.vec"
    RESULT_VARIABLE simulation_result
)
if(NOT simulation_result EQUAL 0)
    message(FATAL_ERROR "okCore co-simulation failed: ${simulation_result}")
endif()
