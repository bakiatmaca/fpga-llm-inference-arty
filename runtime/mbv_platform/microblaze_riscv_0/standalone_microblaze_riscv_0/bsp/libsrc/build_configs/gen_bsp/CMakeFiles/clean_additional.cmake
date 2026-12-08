# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "/home/dfix/workspace/Lxport/codes/fpga-llm-inference-arty/runtime/mbv_platform/microblaze_riscv_0/standalone_microblaze_riscv_0/bsp/include/sleep.h"
  "/home/dfix/workspace/Lxport/codes/fpga-llm-inference-arty/runtime/mbv_platform/microblaze_riscv_0/standalone_microblaze_riscv_0/bsp/include/xiltimer.h"
  "/home/dfix/workspace/Lxport/codes/fpga-llm-inference-arty/runtime/mbv_platform/microblaze_riscv_0/standalone_microblaze_riscv_0/bsp/include/xtimer_config.h"
  "/home/dfix/workspace/Lxport/codes/fpga-llm-inference-arty/runtime/mbv_platform/microblaze_riscv_0/standalone_microblaze_riscv_0/bsp/lib/libxiltimer.a"
  )
endif()
