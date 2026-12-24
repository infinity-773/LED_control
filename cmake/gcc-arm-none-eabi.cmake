set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(_LOCAL_TOOLS_FILE "${CMAKE_CURRENT_LIST_DIR}/local-tools.cmake")
if(NOT EXISTS "${_LOCAL_TOOLS_FILE}")
    message(FATAL_ERROR
        "Missing cmake/local-tools.cmake.\n"
        "Set ARM_TOOLCHAIN_ROOT and NINJA_EXECUTABLE in that file.")
endif()
include("${_LOCAL_TOOLS_FILE}")

if(NOT EXISTS "${ARM_TOOLCHAIN_ROOT}/bin/arm-none-eabi-gcc.exe")
    message(FATAL_ERROR "ARM GCC not found at: ${ARM_TOOLCHAIN_ROOT}/bin/arm-none-eabi-gcc.exe")
endif()
if(NOT EXISTS "${NINJA_EXECUTABLE}")
    message(FATAL_ERROR "Ninja not found at: ${NINJA_EXECUTABLE}")
endif()

set(TOOLCHAIN_PREFIX "${ARM_TOOLCHAIN_ROOT}/bin/arm-none-eabi-")
set(CMAKE_MAKE_PROGRAM "${NINJA_EXECUTABLE}" CACHE FILEPATH "Ninja executable" FORCE)

set(CMAKE_C_COMPILER                "${TOOLCHAIN_PREFIX}gcc.exe")
set(CMAKE_ASM_COMPILER              "${CMAKE_C_COMPILER}")
set(CMAKE_CXX_COMPILER              "${TOOLCHAIN_PREFIX}g++.exe")
set(CMAKE_LINKER                    "${TOOLCHAIN_PREFIX}g++.exe")
set(CMAKE_AR                        "${TOOLCHAIN_PREFIX}ar.exe")
set(CMAKE_RANLIB                    "${TOOLCHAIN_PREFIX}ranlib.exe")
set(CMAKE_OBJCOPY                   "${TOOLCHAIN_PREFIX}objcopy.exe")
set(CMAKE_SIZE                      "${TOOLCHAIN_PREFIX}size.exe")

set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C       ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".elf")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if(NOT STM32_CPU)
    set(STM32_CPU "cortex-m3")
endif()
set(TARGET_FLAGS "-mcpu=${STM32_CPU} ")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${TARGET_FLAGS}")
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -fdata-sections -ffunction-sections -fstack-usage")

set(CMAKE_C_FLAGS_DEBUG "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE "-Os -g0")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -g0")
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")

set(CMAKE_EXE_LINKER_FLAGS "${TARGET_FLAGS}")

if(STM32_LINKER_SCRIPT)
    set(_STM32_LINKER_SCRIPT "${STM32_LINKER_SCRIPT}")
else()
    file(GLOB _STM32_LINKER_SCRIPTS "${CMAKE_SOURCE_DIR}/*.ld")
    list(LENGTH _STM32_LINKER_SCRIPTS _STM32_LINKER_SCRIPT_COUNT)
    if(_STM32_LINKER_SCRIPT_COUNT EQUAL 1)
        list(GET _STM32_LINKER_SCRIPTS 0 _STM32_LINKER_SCRIPT)
    endif()
endif()

if(_STM32_LINKER_SCRIPT)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -T \"${_STM32_LINKER_SCRIPT}\"")
endif()

set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --specs=nano.specs")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--print-memory-usage")
set(TOOLCHAIN_LINK_LIBRARIES "m")
