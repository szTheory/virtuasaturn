cmake_minimum_required(VERSION 3.21)

project(VirtuaSaturn LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(VS_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(VS_ENABLE_APPKIT "Build the native macOS public consumer" ON)
# Native tests start AppKit programs: registered, and the installed route given --native, only on request
# (scripts/check.py --native passes ON on macOS); the app and test executables still build by default.
option(VS_ENABLE_NATIVE_TESTS "Register native AppKit tests and run the installed route natively" OFF)
# Optional Linux libretro core. Default OFF; the macOS headless gate and the
# existing static library, CLI and AppKit targets are unchanged.
option(VS_ENABLE_LIBRETRO "Build the libretro core" OFF)
option(VS_ENABLE_RETAIL_PROBE "Build the private retail boot probe (not installed, not a test)" OFF)

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
else()
    message(FATAL_ERROR "VirtuaSaturn requires a GNU or Clang C compiler with strict warning support")
endif()

if(VS_ENABLE_SANITIZERS)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "^(Clang|AppleClang)$")
        message(FATAL_ERROR "VS_ENABLE_SANITIZERS requires a Clang C compiler with ASan and UBSan support")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(virtuasaturn STATIC src/core.c src/onchip.c src/scsp.c src/scu.c src/smpc.c src/cd.c src/vdp2.c src/sh2.c src/sh2_decode.c)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
if(APPLE)
    # Apple's install-time ranlib refreshes the archive index timestamp.
    # Normalize both indices so installed bytes remain the tested build bytes.
    add_custom_command(TARGET virtuasaturn POST_BUILD
        COMMAND "${CMAKE_RANLIB}" -D "$<TARGET_FILE:virtuasaturn>"
        VERBATIM)
endif()
if(VS_ENABLE_SANITIZERS)
    target_link_options(virtuasaturn PUBLIC -fsanitize=address,undefined)
endif()
target_include_directories(virtuasaturn
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
configure_package_config_file(cmake/VirtuaSaturnConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/VirtuaSaturnConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/VirtuaSaturn")
install(TARGETS virtuasaturn EXPORT VirtuaSaturnTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
if(APPLE)
    install(CODE "execute_process(COMMAND \"${CMAKE_RANLIB}\" -D
        \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/$<TARGET_FILE_NAME:virtuasaturn>\"
        COMMAND_ERROR_IS_FATAL ANY)")
endif()
install(FILES include/virtuasaturn/core.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/virtuasaturn")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/VirtuaSaturnConfig.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/VirtuaSaturn")
install(EXPORT VirtuaSaturnTargets NAMESPACE VirtuaSaturn::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/VirtuaSaturn")

if(VS_ENABLE_LIBRETRO)
    # The core, its linker version script and the Docker recipe are Linux
    # x86_64-specific. On macOS there is no version script, so the dylib would
    # export every default-visibility vs_* symbol pulled from virtuasaturn.a.
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "VS_ENABLE_LIBRETRO requires a Linux host")
    endif()
    # 45 IN-06: the wrapper submits the machine's native-endian S16 samples and
    # the smoke test compares the committed reference WAV's little-endian PCM
    # bytes, so a big-endian host would fail. Refuse it at configure time even
    # with BUILD_TESTING=OFF: the shipped artifact is qualified little-endian.
    include(TestBigEndian)
    test_big_endian(VS_BIG_ENDIAN)
    if(VS_BIG_ENDIAN)
        message(FATAL_ERROR "VS_ENABLE_LIBRETRO requires a little-endian host")
    endif()
    # The static archive must be position-independent to link into a shared object.
    set_target_properties(virtuasaturn PROPERTIES POSITION_INDEPENDENT_CODE ON)

    add_library(virtuasaturn_libretro SHARED src/libretro.c)
    target_link_libraries(virtuasaturn_libretro PRIVATE virtuasaturn)
    target_include_directories(virtuasaturn_libretro SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libretro")
    target_compile_options(virtuasaturn_libretro PRIVATE -fvisibility=hidden)

    # RetroArch expects virtuasaturn_libretro.so, not a lib-prefixed or
    # SOVERSIONed file; the linker version script exposes only retro_* symbols.
    set_target_properties(virtuasaturn_libretro PROPERTIES
        PREFIX ""
        OUTPUT_NAME "virtuasaturn_libretro")

    target_link_options(virtuasaturn_libretro PRIVATE
        "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/libretro.map")

    install(TARGETS virtuasaturn_libretro LIBRARY
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/libretro")
    install(FILES virtuasaturn_libretro.info
        DESTINATION "${CMAKE_INSTALL_DATADIR}/libretro/info")
endif()

add_executable(virtuasaturn-headless src/headless.c)
target_link_libraries(virtuasaturn-headless PRIVATE virtuasaturn)
target_compile_definitions(virtuasaturn-headless PRIVATE
    VS_BUILD_COMPILER_ID="${CMAKE_C_COMPILER_ID}"
    VS_BUILD_COMPILER_VERSION="${CMAKE_C_COMPILER_VERSION}"
    VS_BUILD_CONFIGURATION="$<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,unspecified>"
)

if(UNIX)
    # Developer-only raw profile-6 execution route; all machine access uses the public API.
    add_executable(virtuasaturn-sh2-run src/sh2_run.c)
    target_link_libraries(virtuasaturn-sh2-run PRIVATE virtuasaturn)
endif()

# Private, opt-in retail boot probe (Phase 69). Default OFF; never installed,
# never a CTest, never a release-tarball member.
if(VS_ENABLE_RETAIL_PROBE)
    add_executable(virtuasaturn-probe src/retail.c)
    target_sources(virtuasaturn-probe PRIVATE
        src/retail_selftest_cd.c
        src/retail_selftest_onchip.c
        src/retail_selftest_scu.c
        src/retail_selftest_smpc.c
    )
    target_link_libraries(virtuasaturn-probe PRIVATE virtuasaturn)
endif()

include(CTest)
if(APPLE AND VS_ENABLE_APPKIT)
    enable_language(OBJC)
    find_library(VS_APPKIT_FRAMEWORK AppKit REQUIRED)
    # Profile-5 offline rendering (D-02): AVAudioEngine manual mode in the host library.
    find_library(VS_AVFAUDIO_FRAMEWORK AVFAudio REQUIRED)
    add_library(virtuasaturn-appkit-host STATIC src/host/macos/appkit_host.m)
    target_compile_options(virtuasaturn-appkit-host PRIVATE -fobjc-arc)
    target_link_libraries(virtuasaturn-appkit-host PUBLIC virtuasaturn "${VS_APPKIT_FRAMEWORK}" "${VS_AVFAUDIO_FRAMEWORK}")
    target_include_directories(virtuasaturn-appkit-host PUBLIC src/host/macos)
    add_executable(virtuasaturn-appkit src/host/macos/main.m)
    target_compile_options(virtuasaturn-appkit PRIVATE -fobjc-arc)
    target_link_libraries(virtuasaturn-appkit PRIVATE virtuasaturn-appkit-host)
    if(BUILD_TESTING)
        add_executable(appkit_background_smoke tests/appkit_background_smoke.m)
        target_compile_options(appkit_background_smoke PRIVATE -fobjc-arc)
        target_link_libraries(appkit_background_smoke PRIVATE virtuasaturn-appkit-host)
        add_executable(appkit_host_integration tests/appkit_host_integration.m)
        target_compile_options(appkit_host_integration PRIVATE -fobjc-arc)
        target_link_libraries(appkit_host_integration PRIVATE virtuasaturn-appkit-host)
        # Background-only offline-render host test (Phase 18 D-07); its runner is
        # tests/appkit_audio_runner.py and its reference path tests/audio_reference.h.
        add_executable(appkit_audio_smoke tests/appkit_audio_smoke.m)
        target_compile_options(appkit_audio_smoke PRIVATE -fobjc-arc)
        target_link_libraries(appkit_audio_smoke PRIVATE virtuasaturn-appkit-host)
    endif()
endif()
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(VS_INSTALLED_MODE_ARGUMENT)
    if(VS_ENABLE_SANITIZERS)
        set(VS_INSTALLED_MODE_ARGUMENT --sanitize)
    endif()
    set(VS_INSTALLED_NATIVE_ARGUMENT)
    if(APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS)
        set(VS_INSTALLED_NATIVE_ARGUMENT --native)
    endif()
    add_test(NAME installed_consumer COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --consumer-source "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed"
        --fixture "${CMAKE_CURRENT_BINARY_DIR}/fixtures/vdp2-frame/program.bin"
        --original-image "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-game/program.bin"
        --original-manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-game/manifest.json"
        ${VS_INSTALLED_MODE_ARGUMENT} ${VS_INSTALLED_NATIVE_ARGUMENT})
    # ctest -j lock groups (Phase 18 D-11); tests/qualification_evidence_contract.py LOCK_GROUPS
    # pins the membership. vs_build_tree: strict no-follow ancestor walks of build-tree reports
    # must not overlap the installed route or build-root temporary directories. vs_sh2_tracer:
    # fixtures/sh2-tracer is rewritten at test time. vs_appkit_process: at most one AppKit
    # process group runs at a time (the installed route launches the copied AppKit wrapper).
    set_tests_properties(installed_consumer PROPERTIES TIMEOUT 45 FIXTURES_SETUP installed_route
        RESOURCE_LOCK "vs_build_tree;vs_appkit_process")
    add_test(NAME installed_copy_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_copy_contract.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(installed_copy_contract PROPERTIES TIMEOUT 10 FIXTURES_REQUIRED installed_route
        RESOURCE_LOCK vs_build_tree)
    add_test(NAME qualification_evidence_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/qualification_evidence_contract.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(qualification_evidence_contract PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_build_tree)

    set(SH2_DIAGNOSTIC_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/sh2-diagnostic")
    set(SH2_DIAGNOSTIC_FIXTURE "${SH2_DIAGNOSTIC_FIXTURE_DIR}/program.bin")
    add_custom_command(
        OUTPUT "${SH2_DIAGNOSTIC_FIXTURE}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/encode.py"
            --output "${SH2_DIAGNOSTIC_FIXTURE}"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/encode.py"
        VERBATIM
    )
    add_custom_target(sh2_diagnostic_fixture DEPENDS "${SH2_DIAGNOSTIC_FIXTURE}")
    add_dependencies(virtuasaturn-headless sh2_diagnostic_fixture)

    set(SH2_TRACER_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/sh2-tracer")
    set(SH2_TRACER_FIXTURE "${SH2_TRACER_FIXTURE_DIR}/program.bin")
    set(SH2_TRACER_TOOL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/research-sh2-toolchain/work/sh-elf")
    set(SH2_TRACER_TOOLS
        "${SH2_TRACER_TOOL_ROOT}/gas/as-new"
        "${SH2_TRACER_TOOL_ROOT}/ld/ld-new"
        "${SH2_TRACER_TOOL_ROOT}/binutils/objcopy"
        "${SH2_TRACER_TOOL_ROOT}/binutils/objdump"
        "${SH2_TRACER_TOOL_ROOT}/binutils/readelf")
    set(SH2_TRACER_TOOL_DEPENDENCIES)
    foreach(SH2_TRACER_TOOL IN LISTS SH2_TRACER_TOOLS)
        if(EXISTS "${SH2_TRACER_TOOL}")
            list(APPEND SH2_TRACER_TOOL_DEPENDENCIES "${SH2_TRACER_TOOL}")
        endif()
    endforeach()
    add_custom_command(
        OUTPUT "${SH2_TRACER_FIXTURE}"
        BYPRODUCTS
            "${SH2_TRACER_FIXTURE_DIR}/program.o"
            "${SH2_TRACER_FIXTURE_DIR}/program.elf"
            "${SH2_TRACER_FIXTURE_DIR}/program.map"
            "${SH2_TRACER_FIXTURE_DIR}/program.lst"
            "${SH2_TRACER_FIXTURE_DIR}/sections.txt"
            "${SH2_TRACER_FIXTURE_DIR}/readelf.txt"
            "${SH2_TRACER_FIXTURE_DIR}/build-evidence.json"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/program.o"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/program.elf"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/program.bin"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/program.map"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/program.lst"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/sections.txt"
            "${SH2_TRACER_FIXTURE_DIR}/repeat/readelf.txt"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --output-dir "${SH2_TRACER_FIXTURE_DIR}" --verify
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/manifest.json"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM
    )
    add_custom_target(sh2_tracer_fixture DEPENDS "${SH2_TRACER_FIXTURE}")
    add_dependencies(virtuasaturn-headless sh2_tracer_fixture)

    set(VDP2_FRAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/vdp2-frame")
    set(VDP2_FRAME_FIXTURE "${VDP2_FRAME_FIXTURE_DIR}/program.bin")
    add_custom_command(
        OUTPUT "${VDP2_FRAME_FIXTURE}"
        BYPRODUCTS
            "${VDP2_FRAME_FIXTURE_DIR}/program.o"
            "${VDP2_FRAME_FIXTURE_DIR}/program.elf"
            "${VDP2_FRAME_FIXTURE_DIR}/program.map"
            "${VDP2_FRAME_FIXTURE_DIR}/program.lst"
            "${VDP2_FRAME_FIXTURE_DIR}/sections.txt"
            "${VDP2_FRAME_FIXTURE_DIR}/readelf.txt"
            "${VDP2_FRAME_FIXTURE_DIR}/build-evidence.json"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/program.o"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/program.elf"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/program.bin"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/program.map"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/program.lst"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/sections.txt"
            "${VDP2_FRAME_FIXTURE_DIR}/repeat/readelf.txt"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture vdp2-frame --output-dir "${VDP2_FRAME_FIXTURE_DIR}" --verify --self-test
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp2-frame/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp2-frame/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM
    )
    add_custom_target(vdp2_frame_fixture DEPENDS "${VDP2_FRAME_FIXTURE}")
    add_dependencies(virtuasaturn-headless vdp2_frame_fixture)

    set(VDP1_DIAGNOSTIC_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/vdp1-diagnostic")
    set(VDP1_DIAGNOSTIC_FIXTURE "${VDP1_DIAGNOSTIC_DIR}/program.bin")
    set(VDP1_DIAGNOSTIC_BYPRODUCTS)
    foreach(PRODUCT program.o program.elf program.map program.lst sections.txt readelf.txt build-evidence.json)
        list(APPEND VDP1_DIAGNOSTIC_BYPRODUCTS "${VDP1_DIAGNOSTIC_DIR}/${PRODUCT}")
    endforeach()
    foreach(PRODUCT program.o program.elf program.bin program.map program.lst sections.txt readelf.txt)
        list(APPEND VDP1_DIAGNOSTIC_BYPRODUCTS "${VDP1_DIAGNOSTIC_DIR}/repeat/${PRODUCT}")
    endforeach()
    add_custom_command(OUTPUT "${VDP1_DIAGNOSTIC_FIXTURE}"
        BYPRODUCTS ${VDP1_DIAGNOSTIC_BYPRODUCTS}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture vdp1-diagnostic --output-dir "${VDP1_DIAGNOSTIC_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py scripts/sh2_vdp1_admission.py
            tests/fixtures/vdp1-diagnostic/program.s
            tests/fixtures/vdp1-diagnostic/manifest.json tests/fixtures/sh2-tracer/workram-h.ld
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(vdp1_diagnostic_fixture DEPENDS "${VDP1_DIAGNOSTIC_FIXTURE}")

    set(AUDIO_DIAGNOSTIC_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/audio-diagnostic")
    set(AUDIO_DIAGNOSTIC_FIXTURE "${AUDIO_DIAGNOSTIC_DIR}/program.bin")
    set(AUDIO_DIAGNOSTIC_BYPRODUCTS)
    foreach(PRODUCT program.o program.elf program.map program.lst sections.txt readelf.txt build-evidence.json)
        list(APPEND AUDIO_DIAGNOSTIC_BYPRODUCTS "${AUDIO_DIAGNOSTIC_DIR}/${PRODUCT}")
    endforeach()
    foreach(PRODUCT program.o program.elf program.bin program.map program.lst sections.txt readelf.txt)
        list(APPEND AUDIO_DIAGNOSTIC_BYPRODUCTS "${AUDIO_DIAGNOSTIC_DIR}/repeat/${PRODUCT}")
    endforeach()
    add_custom_command(OUTPUT "${AUDIO_DIAGNOSTIC_FIXTURE}"
        BYPRODUCTS ${AUDIO_DIAGNOSTIC_BYPRODUCTS}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture audio-diagnostic --output-dir "${AUDIO_DIAGNOSTIC_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py scripts/sh2_audio_admission.py
            tests/fixtures/audio-diagnostic/program.s tests/fixtures/audio-diagnostic/manifest.json
            tests/fixtures/sh2-tracer/workram-h.ld ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(audio_diagnostic_fixture DEPENDS "${AUDIO_DIAGNOSTIC_FIXTURE}")

    set(AUDIO_GAME_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/audio-four-cell-game")
    set(AUDIO_GAME_FIXTURE "${AUDIO_GAME_DIR}/program.bin")
    set(AUDIO_GAME_BYPRODUCTS)
    foreach(PRODUCT program.o program.elf program.map program.lst sections.txt readelf.txt build-evidence.json)
        list(APPEND AUDIO_GAME_BYPRODUCTS "${AUDIO_GAME_DIR}/${PRODUCT}")
    endforeach()
    foreach(PRODUCT program.o program.elf program.bin program.map program.lst sections.txt readelf.txt)
        list(APPEND AUDIO_GAME_BYPRODUCTS "${AUDIO_GAME_DIR}/repeat/${PRODUCT}")
    endforeach()
    add_custom_command(OUTPUT "${AUDIO_GAME_FIXTURE}"
        BYPRODUCTS ${AUDIO_GAME_BYPRODUCTS}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture audio-four-cell-game --output-dir "${AUDIO_GAME_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py scripts/sh2_audio_admission.py
            scripts/sh2_audio_game_admission.py
            tests/fixtures/audio-four-cell-game/program.s tests/fixtures/audio-four-cell-game/manifest.json
            tests/fixtures/original-four-cell-graphics/program.s
            tests/fixtures/original-four-cell-graphics/manifest.json
            tests/fixtures/sh2-tracer/workram-h.ld ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(audio_game_fixture DEPENDS "${AUDIO_GAME_FIXTURE}")

    set(SHARED_INTERACTION_FIXTURE "${CMAKE_CURRENT_BINARY_DIR}/fixtures/shared-interaction/program.bin")
    add_custom_command(
        OUTPUT "${SHARED_INTERACTION_FIXTURE}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shared-interaction/encode.py"
            --output "${SHARED_INTERACTION_FIXTURE}"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shared-interaction/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shared-interaction/encode.py"
        VERBATIM
    )
    add_custom_target(shared_interaction_fixture DEPENDS "${SHARED_INTERACTION_FIXTURE}")
    add_dependencies(virtuasaturn-headless shared_interaction_fixture)
    add_test(NAME headless_interaction_record
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/interaction_record.py"
            --runner $<TARGET_FILE:virtuasaturn-headless>
            --fixture "${SHARED_INTERACTION_FIXTURE}")
    set_tests_properties(headless_interaction_record PROPERTIES TIMEOUT 45)

    add_test(NAME lifecycle_headless COMMAND virtuasaturn-headless)
    set_tests_properties(lifecycle_headless PROPERTIES TIMEOUT 10)

    add_test(
        NAME headless_diagnostic_record
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/headless_record.py"
            --runner $<TARGET_FILE:virtuasaturn-headless>
            --fixture "${SH2_DIAGNOSTIC_FIXTURE}"
    )
    set_tests_properties(headless_diagnostic_record PROPERTIES TIMEOUT 10)

    add_executable(lifecycle_smoke tests/lifecycle_smoke.c)
    target_link_libraries(lifecycle_smoke PRIVATE virtuasaturn)
    add_test(NAME lifecycle_contract COMMAND lifecycle_smoke)
    set_tests_properties(lifecycle_contract PROPERTIES TIMEOUT 10)

    add_executable(profile_contract_tests tests/profile_contract.c)
    add_executable(graphics_profile_contract tests/graphics_profile_contract.c)
    add_executable(vdp1_diagnostic_contract tests/vdp1_diagnostic_contract.c)
    target_link_libraries(vdp1_diagnostic_contract PRIVATE virtuasaturn)
    add_dependencies(vdp1_diagnostic_contract vdp1_diagnostic_fixture)
    add_test(NAME vdp1_diagnostic_baseline COMMAND vdp1_diagnostic_contract
        --fixture "${VDP1_DIAGNOSTIC_FIXTURE}")
    set_tests_properties(vdp1_diagnostic_baseline PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "VDP1 diagnostic baseline passed")
    add_test(NAME vdp1_diagnostic_drawing COMMAND vdp1_diagnostic_contract
        --fixture "${VDP1_DIAGNOSTIC_FIXTURE}" --drawing)
    set_tests_properties(vdp1_diagnostic_drawing PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "VDP1 diagnostic drawing passed")
    add_dependencies(vdp1_diagnostic_contract graphics_profile_contract graphics_work_overflow)
    add_test(NAME vdp1_diagnostic_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/vdp1_diagnostic_contract_runner.py"
        --runner $<TARGET_FILE:vdp1_diagnostic_contract> --fixture "${VDP1_DIAGNOSTIC_FIXTURE}"
        --overflow-runner $<TARGET_FILE:graphics_work_overflow>
        --engine-runner $<TARGET_FILE:graphics_profile_contract>
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp1-diagnostic/manifest.json"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp1-diagnostic/expected-vectors.json")
    set_tests_properties(vdp1_diagnostic_contract PROPERTIES TIMEOUT 30
        PASS_REGULAR_EXPRESSION "VDP1 diagnostic contract passed")
    target_link_libraries(graphics_profile_contract PRIVATE virtuasaturn)
    add_test(NAME graphics_profile_contract COMMAND graphics_profile_contract)
    set_tests_properties(graphics_profile_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "graphics_profile_contract: PASS")
    add_executable(audio_profile_contract_tests tests/audio_profile_contract.c)
    target_link_libraries(audio_profile_contract_tests PRIVATE virtuasaturn)
    add_dependencies(audio_profile_contract_tests audio_diagnostic_fixture)
    add_executable(audio_slot_player tests/audio_slot_player.c)
    target_link_libraries(audio_slot_player PRIVATE virtuasaturn)
    add_test(NAME audio_profile_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_profile_contract_runner.py"
        --runner $<TARGET_FILE:audio_profile_contract_tests>
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-diagnostic/expected-vectors.json"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-diagnostic/manifest.json"
        --admission "${AUDIO_DIAGNOSTIC_DIR}/build-evidence.json"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-diagnostic/oracle.py"
        --program "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-diagnostic/program.s"
        --record "${CMAKE_CURRENT_SOURCE_DIR}/docs/audio-profile.md"
        --player $<TARGET_FILE:audio_slot_player> --image "${AUDIO_DIAGNOSTIC_DIR}/program.bin")
    set_tests_properties(audio_profile_contract PROPERTIES TIMEOUT 15
        PASS_REGULAR_EXPRESSION "audio profile contract passed")
    add_test(NAME audio_slot_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_slot_contract_runner.py"
        --player $<TARGET_FILE:audio_slot_player>
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-slot-cases/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-slot-cases/expected-vectors.json")
    set_tests_properties(audio_slot_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio slot contract passed")
    add_executable(audio_access_contract_tests tests/audio_access_contract.c)
    target_link_libraries(audio_access_contract_tests PRIVATE virtuasaturn)
    add_test(NAME audio_access_contract COMMAND audio_access_contract_tests)
    set_tests_properties(audio_access_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio_access_contract: PASS")
    target_link_libraries(profile_contract_tests PRIVATE virtuasaturn)
    add_test(NAME profile_contract COMMAND profile_contract_tests profile)
    add_test(NAME output_capabilities COMMAND profile_contract_tests outputs)
    set_tests_properties(profile_contract output_capabilities PROPERTIES TIMEOUT 10)

    add_executable(execution_contract tests/execution_contract.c)
    target_link_libraries(execution_contract PRIVATE virtuasaturn)
    add_test(NAME execution_contract COMMAND execution_contract)
    set_tests_properties(execution_contract PROPERTIES TIMEOUT 10)

    add_executable(execution_overflow tests/execution_overflow.c src/smpc.c src/cd.c)
    add_executable(graphics_work_overflow tests/graphics_work_overflow.c src/smpc.c src/cd.c)
    target_include_directories(graphics_work_overflow PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_test(NAME graphics_work_overflow COMMAND graphics_work_overflow)
    set_tests_properties(graphics_work_overflow PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "graphics_work_overflow: PASS")
    target_include_directories(execution_overflow PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_test(NAME execution_overflow COMMAND execution_overflow)
    set_tests_properties(execution_overflow PROPERTIES TIMEOUT 10)
    add_executable(audio_fault_contract tests/audio_fault_contract.c src/smpc.c src/cd.c)
    target_include_directories(audio_fault_contract PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_test(NAME audio_fault_contract COMMAND audio_fault_contract)
    set_tests_properties(audio_fault_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio_fault_contract: PASS")

    add_executable(shared_machine_contract tests/shared_machine_contract.c)
    target_link_libraries(shared_machine_contract PRIVATE virtuasaturn)
    add_test(NAME shared_machine_contract COMMAND shared_machine_contract)
    set_tests_properties(shared_machine_contract PROPERTIES TIMEOUT 10)

    add_executable(direct_load_contract tests/direct_load_contract.c)
    target_link_libraries(direct_load_contract PRIVATE virtuasaturn)
    set(VS_ILLEGAL_SLOT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_ILLEGAL_SLOT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME direct_load_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/illegal_slot_mutation_contract.py"
        --baseline $<TARGET_FILE:direct_load_contract>
        --compiler ${CMAKE_C_COMPILER}
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        ${VS_ILLEGAL_SLOT_SANITIZER_ARGUMENT})
    set_tests_properties(direct_load_contract PROPERTIES TIMEOUT 10)

    add_executable(vdp2_frame_contract tests/vdp2_frame_contract.c)
    add_executable(original_game_contract tests/original_game_contract.c)
    add_executable(original_graphics_game_contract tests/original_graphics_game_contract.c)
    target_link_libraries(original_graphics_game_contract PRIVATE virtuasaturn)
    target_compile_definitions(original_graphics_game_contract PRIVATE
        VS_BUILD_COMPILER_ID="${CMAKE_C_COMPILER_ID}"
        VS_BUILD_COMPILER_VERSION="${CMAKE_C_COMPILER_VERSION}"
        VS_BUILD_CONFIGURATION="$<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,unspecified>")
    set(ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-four-cell-graphics")
    add_custom_command(OUTPUT "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"
            "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture original-four-cell-graphics --output-dir "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py tests/fixtures/original-four-cell-graphics/program.s
            tests/fixtures/original-four-cell-graphics/manifest.json tests/fixtures/sh2-tracer/workram-h.ld
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_graphics_game_fixture DEPENDS
        "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_graphics_game_contract original_graphics_game_fixture)
    add_executable(installed_graphics_consumer tests/installed/graphics_consumer.c)
    target_link_libraries(installed_graphics_consumer PRIVATE virtuasaturn)
    target_compile_options(installed_graphics_consumer PRIVATE -Wall -Wextra -Wpedantic -Werror)
    add_dependencies(installed_graphics_consumer original_graphics_game_fixture vdp1_diagnostic_fixture)
    add_test(NAME installed_graphics_public COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}" --graphics-public-only)
    set_tests_properties(installed_graphics_public PROPERTIES TIMEOUT 30)
    # Unregistered development twin of the installed audio consumer (Phase 18 D-08): run headless
    # by tests/installed_consumer.py --audio-public-only. Registered tests must equal REQUIRED.
    add_executable(installed_audio_consumer tests/installed/audio_consumer.c)
    target_link_libraries(installed_audio_consumer PRIVATE virtuasaturn)
    target_compile_options(installed_audio_consumer PRIVATE -Wall -Wextra -Wpedantic -Werror)
    add_dependencies(installed_audio_consumer audio_game_fixture)
    add_test(NAME installed_graphics_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}" --validate graphics_public ${VS_INSTALLED_MODE_ARGUMENT})
    set_tests_properties(installed_graphics_contract PROPERTIES TIMEOUT 15 FIXTURES_REQUIRED installed_route
        RESOURCE_LOCK vs_build_tree)
    if(TARGET appkit_background_smoke)
        add_dependencies(appkit_background_smoke original_graphics_game_fixture original_game_fixture)
    endif()
    # The wrapper runs this same positive binary with full-frame/capture checks
    # and negative controls; a second direct positive duplicated its guest work.
    add_test(NAME original_graphics_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_graphics_game_runner.py"
        --runner $<TARGET_FILE:original_graphics_game_contract>
        --fixture "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-four-cell-graphics/manifest.json"
        --admission "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-four-cell-graphics")
    set_tests_properties(original_graphics_game_contract PROPERTIES TIMEOUT 30 RESOURCE_LOCK vs_build_tree)
    # Test-only public-API consumer of the audible fork (profile 5): schedule, advance, drain, WAV.
    add_executable(original_audio_game_consumer tests/original_audio_game_consumer.c)
    target_link_libraries(original_audio_game_consumer PRIVATE virtuasaturn)
    add_dependencies(original_audio_game_consumer audio_game_fixture original_graphics_game_fixture)
    add_test(NAME original_audio_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_audio_game_runner.py"
        --consumer $<TARGET_FILE:original_audio_game_consumer>
        --fixture "${AUDIO_GAME_FIXTURE}"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/manifest.json"
        --admission "${AUDIO_GAME_DIR}/build-evidence.json"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/oracle.py"
        --program "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/program.s"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/expected-vectors.json"
        --baseline-fixture "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"
        --baseline-manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-four-cell-graphics/manifest.json"
        --slot-oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-slot-cases/oracle.py"
        --diagnostic-oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-diagnostic/oracle.py"
        --player $<TARGET_FILE:audio_slot_player>
        --out-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/audio-four-cell-game")
    set_tests_properties(original_audio_game_contract PROPERTIES TIMEOUT 20
        PASS_REGULAR_EXPRESSION "original audio game contract passed")
    # Validator only (Phase 18 D-09, correction 6): the installed route's audio_public record plus the
    # tie of its PCM digest to Phase 17's audio-digest.json, which original_audio_game_contract writes.
    add_test(NAME installed_audio_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}" --validate audio ${VS_INSTALLED_MODE_ARGUMENT})
    set_tests_properties(installed_audio_contract PROPERTIES TIMEOUT 15 FIXTURES_REQUIRED installed_route
        DEPENDS original_audio_game_contract RESOURCE_LOCK vs_build_tree)
    # Headless contract for the host audio sink header (Phase 18 D-01/D-03): real profile-5
    # instances, no AppKit or AVFAudio; it writes no file, so it has no fixture or lock.
    add_executable(host_audio_sink_contract tests/host_audio_sink_contract.c)
    target_link_libraries(host_audio_sink_contract PRIVATE virtuasaturn)
    target_include_directories(host_audio_sink_contract PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/host/macos
        ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_dependencies(host_audio_sink_contract audio_game_fixture)
    add_test(NAME host_audio_sink_contract COMMAND host_audio_sink_contract --fixture "${AUDIO_GAME_FIXTURE}")
    set_tests_properties(host_audio_sink_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "host_audio_sink_contract: PASS")
    # Both oracle self-checks, record-row classes and the game-vs-slot render cross-check (IN-04).
    add_test(NAME audio_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_oracle_self_check.py"
        --game-oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/oracle.py"
        --slot-oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-slot-cases/oracle.py"
        --record "${CMAKE_CURRENT_SOURCE_DIR}/docs/audio-profile.md")
    set_tests_properties(audio_oracle_self_check PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio oracle self-check passed")
    target_link_libraries(original_game_contract PRIVATE virtuasaturn)
    target_compile_definitions(original_game_contract PRIVATE
        VS_BUILD_COMPILER_ID="${CMAKE_C_COMPILER_ID}"
        VS_BUILD_COMPILER_VERSION="${CMAKE_C_COMPILER_VERSION}"
        VS_BUILD_CONFIGURATION="$<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,unspecified>")
    set(ORIGINAL_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-game")
    add_custom_command(OUTPUT "${ORIGINAL_GAME_FIXTURE_DIR}/program.bin"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture original-game --output-dir "${ORIGINAL_GAME_FIXTURE_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py tests/fixtures/original-game/program.s
            tests/fixtures/original-game/manifest.json tests/fixtures/sh2-tracer/workram-h.ld
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_game_fixture DEPENDS "${ORIGINAL_GAME_FIXTURE_DIR}/program.bin")
    add_dependencies(original_game_contract original_game_fixture)
    add_test(NAME graphics_legacy_game COMMAND original_game_contract --fixture
        "${ORIGINAL_GAME_FIXTURE_DIR}/program.bin")
    set_tests_properties(graphics_legacy_game PROPERTIES TIMEOUT 15
        PASS_REGULAR_EXPRESSION "\"status\":\"pass\"")
    add_test(NAME original_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
        --build-dir "${CMAKE_CURRENT_BINARY_DIR}" --validate original_game ${VS_INSTALLED_MODE_ARGUMENT})
    set_tests_properties(original_game_contract PROPERTIES TIMEOUT 15 FIXTURES_REQUIRED installed_route
        RESOURCE_LOCK vs_build_tree)
    if(APPLE AND VS_ENABLE_APPKIT)
        add_dependencies(appkit_host_integration original_game_fixture)
        add_dependencies(appkit_audio_smoke audio_game_fixture)
    endif()
    # The AppKit tests start native programs: registered only when asked for (VS_ENABLE_NATIVE_TESTS).
    if(APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS)
        add_test(NAME appkit_background_smoke COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer.py"
            --build-dir "${CMAKE_CURRENT_BINARY_DIR}" --validate appkit_background ${VS_INSTALLED_MODE_ARGUMENT})
        set_tests_properties(appkit_background_smoke PROPERTIES TIMEOUT 15 FIXTURES_REQUIRED installed_route
            RESOURCE_LOCK vs_build_tree)
        # Background-only offline-render host test (Phase 18 D-07, D-14): the smoke's probe and
        # main children, the production app and three --audio-live refusals, all background.
        # No FIXTURES_REQUIRED: no installed fixture can be inserted ahead of it. No vs_build_tree
        # lock: it writes only inside its configure-time appkit-audio/ directory and reads the
        # fixture with a plain no-follow open. vs_appkit_process (shared with installed_consumer,
        # whose route runs the copied AppKit wrapper): the two AppKit process groups never overlap.
        # TIMEOUT 20 holds the runner's 18 s overall deadline over 16.5 s of child deadlines.
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/appkit-audio")
        set(VS_APPKIT_AUDIO_MODE_ARGUMENT)
        if(VS_ENABLE_SANITIZERS)
            set(VS_APPKIT_AUDIO_MODE_ARGUMENT --sanitized)
        endif()
        add_test(NAME appkit_audio_smoke COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/appkit_audio_runner.py"
            --runner $<TARGET_FILE:appkit_audio_smoke> --app $<TARGET_FILE:virtuasaturn-appkit>
            --fixture "${AUDIO_GAME_FIXTURE}"
            --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/expected-vectors.json"
            --host-source "${CMAKE_CURRENT_SOURCE_DIR}/src/host/macos/appkit_host.m"
            --output "${CMAKE_CURRENT_BINARY_DIR}/appkit-audio/appkit-audio-evidence.json"
            ${VS_APPKIT_AUDIO_MODE_ARGUMENT})
        set_tests_properties(appkit_audio_smoke PROPERTIES TIMEOUT 20
            PASS_REGULAR_EXPRESSION "appkit audio smoke passed" RESOURCE_LOCK vs_appkit_process)
    endif()
    add_executable(smpc_contract tests/smpc_contract.c src/smpc.c src/cd.c)
    target_include_directories(smpc_contract PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set(SMPC_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/smpc-pad")
    add_custom_command(OUTPUT "${SMPC_FIXTURE_DIR}/program.bin"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --fixture smpc-pad --output-dir "${SMPC_FIXTURE_DIR}" --verify --self-test
        DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py tests/fixtures/smpc-pad/program.s
            tests/fixtures/smpc-pad/manifest.json tests/fixtures/sh2-tracer/workram-h.ld
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(smpc_pad_fixture DEPENDS "${SMPC_FIXTURE_DIR}/program.bin")
    add_dependencies(smpc_contract smpc_pad_fixture)
    add_test(NAME smpc_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/smpc_contract_runner.py"
        $<TARGET_FILE:smpc_contract> "${SMPC_FIXTURE_DIR}/program.bin")
    set_tests_properties(smpc_contract PROPERTIES TIMEOUT 10)
    target_link_libraries(vdp2_frame_contract PRIVATE virtuasaturn)
    add_dependencies(vdp2_frame_contract vdp2_frame_fixture)
    add_test(NAME vdp2_frame_contract
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/vdp2_frame_contract_runner.py"
            --runner $<TARGET_FILE:vdp2_frame_contract>
            --fixture "${VDP2_FRAME_FIXTURE}")
    set_tests_properties(vdp2_frame_contract PROPERTIES TIMEOUT 10)
    add_dependencies(direct_load_contract sh2_tracer_fixture)
    add_test(NAME direct_load_assembled
        COMMAND direct_load_contract --fixture "${SH2_TRACER_FIXTURE}")
    set_tests_properties(direct_load_assembled PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_sh2_tracer)
    add_test(NAME sh2_tracer_fixture_contract
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_tracer.py"
            --output-dir "${SH2_TRACER_FIXTURE_DIR}" --verify --self-test)
    set_tests_properties(sh2_tracer_fixture_contract PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_sh2_tracer)
    add_test(NAME headless_tracer_record
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tracer_record.py"
            --runner $<TARGET_FILE:virtuasaturn-headless>
            --fixture "${SH2_TRACER_FIXTURE}"
            --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/manifest.json")
    set_tests_properties(headless_tracer_record PROPERTIES TIMEOUT 30 RESOURCE_LOCK vs_sh2_tracer)

    add_executable(media_contract tests/media_contract.c)
    target_link_libraries(media_contract PRIVATE virtuasaturn)
    add_test(NAME media_contract COMMAND media_contract)
    set_tests_properties(media_contract PROPERTIES TIMEOUT 10)

    add_executable(persistence_contract tests/persistence_contract.c)
    target_link_libraries(persistence_contract PRIVATE virtuasaturn)
    add_test(NAME persistence_contract COMMAND persistence_contract)
    set_tests_properties(persistence_contract PROPERTIES TIMEOUT 10)

    # Must-fail control for halting sanitizer builds (Phase 19 D-09): the runner passes only when a sanitized
    # build halts at a signed overflow; plain mode runs the clean path only. No fixture, lock or inverted result.
    add_executable(sanitizer_halt_control tests/sanitizer_halt_control.c)
    add_test(NAME sanitizer_halt_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/sanitizer_halt_contract.py"
        --runner $<TARGET_FILE:sanitizer_halt_control> ${VS_INSTALLED_MODE_ARGUMENT})
    set_tests_properties(sanitizer_halt_contract PROPERTIES TIMEOUT 10)

    # Headless runner self-test (Phase 19 D-11): --self-test returns before the run path and starts only
    # isolated Python children; it needs no AppKit target, so it is registered on every platform.
    add_test(NAME appkit_audio_runner_self_test COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/appkit_audio_runner.py" --self-test
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/expected-vectors.json"
        --host-source "${CMAKE_CURRENT_SOURCE_DIR}/src/host/macos/appkit_host.m")
    set_tests_properties(appkit_audio_runner_self_test PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "appkit audio runner self-test passed")

    # Decoder oracle dumper and its generated one-row mutant (Phase 20 D-06, D-08). Build targets only:
    # the comparison runner tests/sh2_decode_oracle.py is registered in a later plan. The mutant is written
    # into the build tree at configure time by replacing one literal that must occur exactly once in the
    # decoder; the shipped decoder carries no hook for it.
    add_executable(sh2_decode_dump tests/sh2_decode_dump.c)
    target_include_directories(sh2_decode_dump PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/sh2_decode.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/sh2_decode.h")
    set(VS_SH2_MUTANT_ORIGINAL "case 0x300cu:")
    set(VS_SH2_MUTANT_REPLACEMENT "case 0x3001u:")
    set(VS_SH2_MUTANT_DIR "${CMAKE_CURRENT_BINARY_DIR}/sh2-decode-mutant")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/sh2_decode.c" VS_SH2_DECODER_SOURCE)
    string(LENGTH "${VS_SH2_MUTANT_ORIGINAL}" VS_SH2_MUTANT_LITERAL_LENGTH)
    string(LENGTH "${VS_SH2_DECODER_SOURCE}" VS_SH2_DECODER_LENGTH)
    string(REPLACE "${VS_SH2_MUTANT_ORIGINAL}" "" VS_SH2_DECODER_STRIPPED "${VS_SH2_DECODER_SOURCE}")
    string(LENGTH "${VS_SH2_DECODER_STRIPPED}" VS_SH2_STRIPPED_LENGTH)
    math(EXPR VS_SH2_MUTANT_OCCURRENCES
        "(${VS_SH2_DECODER_LENGTH} - ${VS_SH2_STRIPPED_LENGTH}) / ${VS_SH2_MUTANT_LITERAL_LENGTH}")
    if(NOT VS_SH2_MUTANT_OCCURRENCES EQUAL 1)
        message(FATAL_ERROR "sh2 decode mutant: expected exactly one occurrence of the mutated literal, found ${VS_SH2_MUTANT_OCCURRENCES}")
    endif()
    string(REPLACE "${VS_SH2_MUTANT_ORIGINAL}" "${VS_SH2_MUTANT_REPLACEMENT}" VS_SH2_MUTANT_SOURCE
        "${VS_SH2_DECODER_SOURCE}")
    file(MAKE_DIRECTORY "${VS_SH2_MUTANT_DIR}")
    file(WRITE "${VS_SH2_MUTANT_DIR}/sh2_decode.c" "${VS_SH2_MUTANT_SOURCE}")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/src/sh2_decode.h" DESTINATION "${VS_SH2_MUTANT_DIR}")
    add_executable(sh2_decode_dump_mutant tests/sh2_decode_dump.c)
    target_include_directories(sh2_decode_dump_mutant PRIVATE "${VS_SH2_MUTANT_DIR}")

    # Phase 20 batched registrations (D-11, D-15): one reviewed change. Every TIMEOUT is 3 times the slowest
    # recorded measurement of that workload, rounded up to a multiple of 5 s, never below 10 s (plan 20-07
    # rule); the two skip-capable tests are exit-code only, a skip (77) is never a pass. No fixture, lock or
    # inverted result: each test writes only under its own directory in the build tree.
    add_executable(profile6_contract tests/profile6_contract.c)
    target_link_libraries(profile6_contract PRIVATE virtuasaturn)
    add_test(NAME profile6_contract COMMAND profile6_contract)
    set_tests_properties(profile6_contract PROPERTIES TIMEOUT 10)

    add_executable(scu_raster_contract tests/scu_raster_contract.c src/smpc.c src/cd.c)
    target_include_directories(scu_raster_contract PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME scu_raster_contract COMMAND scu_raster_contract)
    set_tests_properties(scu_raster_contract PROPERTIES TIMEOUT 10)

    # Copy-tree mutation harness (QUAL-02): scu_raster_contract.c textual-includes the five
    # sources, so the harness copies them into a scratch tree and patches the copy. TIMEOUT 30 s
    # is 3x the slowest recorded full serial run (9.9 s sanitized, 4.4 s plain), rounded up to 5 s.
    set(VS_PROFILE6_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_PROFILE6_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME profile6_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile6_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_PROFILE6_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(profile6_mutant_contract PROPERTIES TIMEOUT 30
        RESOURCE_LOCK vs_build_tree)

    add_executable(profile6_interrupt_contract tests/profile6_interrupt_contract.c)
    target_link_libraries(profile6_interrupt_contract PRIVATE virtuasaturn)

    if(TARGET virtuasaturn-sh2-run)
        add_test(NAME profile6_runner_contract COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile6_runner_contract.py"
            --runner $<TARGET_FILE:virtuasaturn-sh2-run>
            --binary-dir "${CMAKE_CURRENT_BINARY_DIR}")
        set_tests_properties(profile6_runner_contract PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_build_tree)
        add_test(NAME profile6_guest_proof COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${CMAKE_CURRENT_BINARY_DIR}/profile6-proof"
            --verify-profile6-proof --public-runner $<TARGET_FILE:virtuasaturn-sh2-run>
            --host-cc ${CMAKE_C_COMPILER})
        set_tests_properties(profile6_guest_proof PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_build_tree)
        add_test(NAME profile6_interrupt_guest COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${CMAKE_CURRENT_BINARY_DIR}/profile6-interrupt"
            --verify-profile6-interrupt
            --public-runner $<TARGET_FILE:virtuasaturn-sh2-run>
            --contract $<TARGET_FILE:profile6_interrupt_contract>
            --host-cc ${CMAKE_C_COMPILER})
        set_tests_properties(profile6_interrupt_guest PROPERTIES TIMEOUT 10
            SKIP_RETURN_CODE 77 RESOURCE_LOCK vs_build_tree)
    endif()

    add_executable(cpu_classification_sweep tests/cpu_classify_sweep.c src/smpc.c src/cd.c)
    target_include_directories(cpu_classification_sweep PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME cpu_classification_sweep COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cpu_classification_contract.py"
        --runner $<TARGET_FILE:cpu_classification_sweep>
        --baseline "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpu-baseline/classification.json")
    set_tests_properties(cpu_classification_sweep PROPERTIES TIMEOUT 10)

    add_executable(sh2_noncontrol_contract tests/sh2_noncontrol_contract.c src/smpc.c src/cd.c)
    target_include_directories(sh2_noncontrol_contract PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME sh2_noncontrol_contract COMMAND sh2_noncontrol_contract)
    set_tests_properties(sh2_noncontrol_contract PROPERTIES TIMEOUT 10)

    add_test(NAME sh2_decode_oracle COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/sh2_decode_oracle.py"
        --dumper $<TARGET_FILE:sh2_decode_dump>
        --mutant-dumper $<TARGET_FILE:sh2_decode_dump_mutant>
        --mode full)
    set_tests_properties(sh2_decode_oracle PROPERTIES TIMEOUT 10 SKIP_RETURN_CODE 77)

    add_test(NAME sh2_kernel_incomplete_control COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
        --output-dir ${CMAKE_CURRENT_BINARY_DIR}/sh2-kernel-incomplete-control
        --self-test --host-cc ${CMAKE_C_COMPILER})
    set_tests_properties(sh2_kernel_incomplete_control PROPERTIES TIMEOUT 10)

    add_executable(kernel_runner tests/kernel_runner.c src/smpc.c src/cd.c)
    target_include_directories(kernel_runner PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME sh2_kernel_oracle COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
        --output-dir ${CMAKE_CURRENT_BINARY_DIR}/sh2-kernel-oracle
        --verify --runner $<TARGET_FILE:kernel_runner>
        --forms-runner $<TARGET_FILE:sh2_noncontrol_contract> --profile 6
        --host-cc ${CMAKE_C_COMPILER})
    set_tests_properties(sh2_kernel_oracle PROPERTIES TIMEOUT 10 SKIP_RETURN_CODE 77)

    # Phase 28 profile-7 colour-RAM seam contract. Registered with no UNIX or
    # virtuasaturn-sh2-run guard: WARNING-1 is mitigated, not closed (Plan 28-02).
    add_executable(tile_profile_cram_contract tests/tile_profile_cram_contract.c)
    target_link_libraries(tile_profile_cram_contract PRIVATE virtuasaturn)
    add_test(NAME tile_profile_cram_contract COMMAND tile_profile_cram_contract)
    set_tests_properties(tile_profile_cram_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "tile_profile_cram_contract: PASS")

    # Phase 34 profile-8 indexed-sprite query contract. Registered with no UNIX
    # or virtuasaturn-sh2-run guard; Plan 34-02 registers the CTest and the
    # 58-test headless selection.
    add_executable(sprite_profile_contract tests/sprite_profile_contract.c)
    target_link_libraries(sprite_profile_contract PRIVATE virtuasaturn)
    add_test(NAME sprite_profile_contract COMMAND sprite_profile_contract)
    set_tests_properties(sprite_profile_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "sprite_profile_contract: PASS")

    # Phase 38 profile-9 command-record and priority query contract. Registered
    # with no UNIX or virtuasaturn-sh2-run guard; Plan 38-03 registers the CTest
    # and the 62-test headless selection.
    add_executable(command_profile_contract tests/command_profile_contract.c)
    target_link_libraries(command_profile_contract PRIVATE virtuasaturn)
    add_test(NAME command_profile_contract COMMAND command_profile_contract)
    set_tests_properties(command_profile_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "command_profile_contract: PASS")

    # Phase 29 profile-7 tile-plane contract (register admission, pure decode,
    # composition). No UNIX or virtuasaturn-sh2-run guard.
    add_executable(tile_plane_contract tests/tile_plane_contract.c)
    target_link_libraries(tile_plane_contract PRIVATE virtuasaturn)
    add_test(NAME tile_plane_contract COMMAND tile_plane_contract)
    set_tests_properties(tile_plane_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "tile_plane_contract: PASS")

    # Phase 30 original profile-7 tile guest. The public-API contract and the
    # regenerated fixture live under one build directory; the builder assembles
    # the guest twice, runs the contract and publishes build-evidence.json. No
    # committed binary and no test registration in this plan (Plan 30-02 adds
    # the registered tests and count literals).
    add_executable(original_tile_game_contract tests/original_tile_game_contract.c)
    target_link_libraries(original_tile_game_contract PRIVATE virtuasaturn)
    set(ORIGINAL_TILE_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-tile-game")
    add_custom_command(
        OUTPUT "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_TILE_GAME_FIXTURE_DIR}" --verify-original-tile-game
            --contract $<TARGET_FILE:original_tile_game_contract>
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_tile_game_fixture DEPENDS
        "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_tile_game_fixture original_tile_game_contract)
    add_dependencies(virtuasaturn-headless original_tile_game_fixture)

    # Phase 33 build-tree frame artifact equality comparator (Plan 33-01). It
    # links the library, re-runs the original tile guest and compares the CLI
    # PPM payload against the actual copied frame with an independent conversion.
    # No CTest registration in this plan; Plan 33-02 registers the controls and
    # the 58-test selection.
    add_executable(frame_artifact_contract tests/frame_artifact_contract.c)
    target_link_libraries(frame_artifact_contract PRIVATE virtuasaturn)
    add_dependencies(frame_artifact_contract original_tile_game_fixture audio_game_fixture)
    # W6: headless_frame_artifact reads the command-demo program.bin; the test
    # name is not a target, so declare the fixture dependency on the contract
    # executable that the test invokes.
    add_dependencies(frame_artifact_contract original_command_game_fixture)
    # The profile-11 dual-plane branch reads the original NBG1 guest's
    # program.bin, so the contract carries the fixture dependency too.
    add_dependencies(frame_artifact_contract original_nbg1_game_fixture)

    # Phase 30 registered tests (Plan 30-02): the public-API tile contract through
    # the bounded Python runner and the independent oracle self-check. Both are
    # registered with no UNIX or TARGET guard (WARNING-1 mitigation carried forward).
    add_test(NAME original_tile_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_tile_game_runner.py"
        --runner $<TARGET_FILE:original_tile_game_contract>
        --fixture "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/manifest.json"
        --admission "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-tile-game")
    set_tests_properties(original_tile_game_contract PROPERTIES TIMEOUT 30)
    add_test(NAME tile_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tile_oracle_self_check.py"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-tile-game/expected-vectors.json"
        --runner $<TARGET_FILE:original_tile_game_contract>
        --fixture "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/program.bin"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-tile-game-oracle")
    set_tests_properties(tile_oracle_self_check PROPERTIES TIMEOUT 30)

    # Phase 36 original profile-8 indexed/priority guest. The public-API
    # contract and the regenerated fixture live under one build directory; the
    # builder assembles the guest twice, runs the contract and publishes
    # build-evidence.json. No committed binary.
    add_executable(original_indexed_game_contract tests/original_indexed_game_contract.c)
    target_link_libraries(original_indexed_game_contract PRIVATE virtuasaturn)
    set(ORIGINAL_INDEXED_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-indexed-game")
    add_custom_command(
        OUTPUT "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}" --verify-original-indexed-game
            --contract $<TARGET_FILE:original_indexed_game_contract>
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_indexed_game_fixture DEPENDS
        "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_indexed_game_fixture original_indexed_game_contract)
    add_dependencies(virtuasaturn-headless original_indexed_game_fixture)

    add_test(NAME original_indexed_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_indexed_game_runner.py"
        --runner $<TARGET_FILE:original_indexed_game_contract>
        --fixture "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/manifest.json"
        --admission "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-indexed-game")
    set_tests_properties(original_indexed_game_contract PROPERTIES TIMEOUT 30)

    # Phase 36 registered oracle self-check (Plan 36-02): the independent indexed/
    # priority oracle recomputes both guest frames with its own address arithmetic
    # and the bounded test cross-checks the full capture bytes, the mutation
    # controls and the stale-vector control. TIMEOUT 30 is the new test bound.
    add_test(NAME indexed_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/indexed_oracle_self_check.py"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-indexed-game/expected-vectors.json"
        --runner $<TARGET_FILE:original_indexed_game_contract>
        --fixture "${ORIGINAL_INDEXED_GAME_FIXTURE_DIR}/program.bin"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-indexed-game-oracle")
    set_tests_properties(indexed_oracle_self_check PROPERTIES TIMEOUT 30)

    # Phase 48 original profile-9 command-list/priority guest. The public-API
    # contract and the regenerated fixture live under one build directory; the
    # builder assembles the guest twice, runs the contract and publishes
    # build-evidence.json. No committed binary.
    add_executable(original_command_game_contract tests/original_command_game_contract.c)
    target_link_libraries(original_command_game_contract PRIVATE virtuasaturn)
    set(ORIGINAL_COMMAND_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-command-game")
    add_custom_command(
        OUTPUT "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}" --verify-original-command-game
            --contract $<TARGET_FILE:original_command_game_contract>
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_command_game_fixture DEPENDS
        "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_command_game_fixture original_command_game_contract)
    add_dependencies(virtuasaturn-headless original_command_game_fixture)

    # Phase 66 original profile-12 VDP1 breadth guest. The builder assembles the
    # guest twice and publishes build-evidence.json; there is no contract binary
    # and no new CTest. The existing headless_frame_artifact test observes the
    # first published frame through the CLI and inverts the PPM against the
    # independent oracle's call_return digest. No committed binary.
    set(ORIGINAL_VDP1_BREADTH_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-vdp1-breadth")
    add_custom_command(
        OUTPUT "${ORIGINAL_VDP1_BREADTH_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_VDP1_BREADTH_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_VDP1_BREADTH_FIXTURE_DIR}" --verify-original-vdp1-breadth
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-vdp1-breadth/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-vdp1-breadth/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-vdp1-breadth/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_vdp1_breadth_fixture DEPENDS
        "${ORIGINAL_VDP1_BREADTH_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_VDP1_BREADTH_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(virtuasaturn-headless original_vdp1_breadth_fixture)

    add_test(NAME original_command_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_command_game_runner.py"
        --runner $<TARGET_FILE:original_command_game_contract>
        --fixture "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/manifest.json"
        --admission "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-command-game")
    set_tests_properties(original_command_game_contract PROPERTIES TIMEOUT 30)

    # Phase 48 registered command oracle self-check (Plan 48-02): the independent
    # command-walk/priority oracle recomputes all six guest frames with its own
    # address arithmetic and the bounded test cross-checks the full capture bytes,
    # the seven rule mutations and the stale-vector control. TIMEOUT 30 is the new
    # test bound; the test carries no RESOURCE_LOCK, mirroring the indexed oracle.
    add_test(NAME command_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/command_oracle_self_check.py"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/expected-vectors.json"
        --runner $<TARGET_FILE:original_command_game_contract>
        --fixture "${ORIGINAL_COMMAND_GAME_FIXTURE_DIR}/program.bin"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-command-game-oracle")
    set_tests_properties(command_oracle_self_check PROPERTIES TIMEOUT 30)

    # Phase 53 original profile-10 address-error guest. The public-API contract and
    # the regenerated fixture live under one build directory; the builder assembles
    # the guest twice, runs the contract and publishes build-evidence.json. No
    # committed binary. The fixture is a build dependency of virtuasaturn-headless
    # so a clean default build produces it before the Plan 53-03 CTest registrations.
    add_executable(original_address_error_contract tests/original_address_error_contract.c)
    target_link_libraries(original_address_error_contract PRIVATE virtuasaturn)
    set(ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-address-error")
    add_custom_command(
        OUTPUT "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}" --verify-original-address-error
            --contract $<TARGET_FILE:original_address_error_contract>
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_address_error_fixture DEPENDS
        "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_address_error_fixture original_address_error_contract)
    add_dependencies(virtuasaturn-headless original_address_error_fixture)

    # Phase 60 original profile-11 dual-plane NBG1 guest. The public-API contract
    # and the regenerated fixture live under one build directory; the builder
    # assembles the guest twice, runs the contract across the seven scenes and
    # publishes build-evidence.json. No committed binary. The fixture is a build
    # dependency of virtuasaturn-headless; the CTest registrations land later.
    add_executable(original_nbg1_game_contract tests/original_nbg1_game_contract.c)
    target_link_libraries(original_nbg1_game_contract PRIVATE virtuasaturn)
    set(ORIGINAL_NBG1_GAME_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/fixtures/original-nbg1-game")
    add_custom_command(
        OUTPUT "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/program.bin"
               "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/build-evidence.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            --output-dir "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}" --verify-original-nbg1-game
            --contract $<TARGET_FILE:original_nbg1_game_contract>
            --host-cc ${CMAKE_C_COMPILER}
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/sh2_admission.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/expected.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-tracer/workram-h.ld"
            ${SH2_TRACER_TOOL_DEPENDENCIES}
        VERBATIM)
    add_custom_target(original_nbg1_game_fixture DEPENDS
        "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/program.bin"
        "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/build-evidence.json")
    add_dependencies(original_nbg1_game_fixture original_nbg1_game_contract)
    add_dependencies(virtuasaturn-headless original_nbg1_game_fixture)

    # Phase 53 address-error oracle self-check. The target depends on the fixture
    # and contract so both are built before the independent oracle runs; the
    # registered CTest below (Plan 53-03) uses the same arguments.
    add_custom_target(original_address_error_oracle
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/address_error_oracle_self_check.py"
            --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/oracle.py"
            --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/expected-vectors.json"
            --runner $<TARGET_FILE:original_address_error_contract>
            --fixture "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/program.bin"
            --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-address-error-oracle"
        DEPENDS original_address_error_fixture original_address_error_contract
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/address_error_oracle_self_check.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/oracle.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/expected-vectors.json"
        VERBATIM)

    # Phase 53 registered original profile-10 address-error guest proof (Plan
    # 53-03): the bounded public runner validates admission, the three recovered
    # faults, the sentinels and the post-recovery frame. TIMEOUT 30 matches the
    # Phase 48 guest proof.
    add_test(NAME address_error_guest_proof COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_address_error_runner.py"
        --runner $<TARGET_FILE:original_address_error_contract>
        --fixture "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/manifest.json"
        --admission "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-address-error")
    set_tests_properties(address_error_guest_proof PROPERTIES TIMEOUT 30)

    # Phase 53 registered address-error oracle self-check (Plan 53-03): the
    # independent manual-derived oracle recomputes every scene, the committed
    # vectors and the frame marker, then applies seven rule mutations and the
    # stale-vector control. TIMEOUT 30 matches the Phase 48 oracle.
    add_test(NAME address_error_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/address_error_oracle_self_check.py"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-address-error/expected-vectors.json"
        --runner $<TARGET_FILE:original_address_error_contract>
        --fixture "${ORIGINAL_ADDRESS_ERROR_FIXTURE_DIR}/program.bin"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-address-error-oracle")
    set_tests_properties(address_error_oracle_self_check PROPERTIES TIMEOUT 30)

    # Phase 53 registered address-error copy-tree mutation harness (Plan 53-03):
    # the command profile contract links the library sources, so the harness
    # copies the contract, the six sources, the private headers and include/ into
    # a scratch tree, applies one literal per named address-error rule, and
    # requires the owning TAP case to fail. TIMEOUT 65 s is 3x the measured
    # slowest full ladder; no existing bound changes.
    set(VS_ADDRESS_ERROR_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_ADDRESS_ERROR_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME address_error_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/address_error_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_ADDRESS_ERROR_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(address_error_mutant_contract PROPERTIES TIMEOUT 65
        RESOURCE_LOCK vs_build_tree)

    # Registered original profile-11 dual-plane NBG1 guest proof (Plan 60-05):
    # the bounded public runner validates the admission, the seven composed
    # frames, the per-scene literals and the negative controls. TIMEOUT 30
    # matches the Phase 53 address-error guest proof.
    add_test(NAME original_nbg1_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_nbg1_game_runner.py"
        --runner $<TARGET_FILE:original_nbg1_game_contract>
        --fixture "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/manifest.json"
        --admission "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-nbg1-game")
    set_tests_properties(original_nbg1_game_contract PROPERTIES TIMEOUT 30)

    # Registered NBG1 independent-oracle self-check (Plan 60-05): the oracle
    # recomputes every frame from its own arithmetic, cross-checks all seven
    # guest captures, and rejects seven rule mutations plus a stale vector.
    # TIMEOUT 30 matches the Phase 53 address-error oracle.
    add_test(NAME nbg1_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/nbg1_oracle_self_check.py"
        --oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/oracle.py"
        --vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/expected-vectors.json"
        --runner $<TARGET_FILE:original_nbg1_game_contract>
        --fixture "${ORIGINAL_NBG1_GAME_FIXTURE_DIR}/program.bin"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-nbg1-game-oracle")
    set_tests_properties(nbg1_oracle_self_check PROPERTIES TIMEOUT 30)

    # Registered NBG1 copy-tree mutation harness (Plan 60-05): the sprite profile
    # contract links the library sources, so the harness copies the contract,
    # the six sources, the private headers and include/ into a scratch tree,
    # applies one literal per named NBG1 rule, and requires the owning TAP case
    # to fail. TIMEOUT 80 s is a new test bound: three times the measured
    # slowest full ladder (sanitized 25.35 s), rounded up; no existing bound
    # changes.
    set(VS_NBG1_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_NBG1_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME nbg1_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/nbg1_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_NBG1_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(nbg1_mutant_contract PROPERTIES TIMEOUT 80
        RESOURCE_LOCK vs_build_tree)

    # Copy-tree tile mutation harness (QUAL-02, Phase 31): tile_plane_contract.c links the library
    # sources, so the harness copies the contract and the six sources into a scratch tree, patches the
    # copy, and requires the owning TAP case to fail. TIMEOUT 90 s is a new test bound finalized from the
    # measured ladder (plain 8.9 s, sanitized 17.1 s: plain under 30 s keeps the 90 s margin); no existing
    # bound changes. Registered with no UNIX or TARGET guard.
    set(VS_TILE_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_TILE_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME tile_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tile_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_TILE_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(tile_mutant_contract PROPERTIES TIMEOUT 90
        RESOURCE_LOCK vs_build_tree)

    # Copy-tree indexed/priority/clipping mutation harness (QUAL-03, Phase 37): the sprite profile
    # contract links the library sources, so the harness copies the contract and the six sources into a
    # scratch tree, patches the copy, and requires the owning TAP case to fail. Phase 66 (Plan 66-02)
    # grew the ladder from 16 to 21 rows; the measured full ladder is now 49.9 s plain / 52.71 s
    # sanitized on the reference host, so only this per-test bound moves to 100 s (the 300 s
    # HEADLESS_DEADLINE and every other per-test bound are unchanged).
    set(VS_INDEXED_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_INDEXED_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME indexed_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/indexed_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_INDEXED_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(indexed_mutant_contract PROPERTIES TIMEOUT 100
        RESOURCE_LOCK vs_build_tree)

    # Phase 48 registered profile-9 command copy-tree mutation harness (Plan 48-03): the command
    # profile contract links the library sources, so the harness copies the contract, the six
    # sources, the private headers and include/ into a scratch tree, applies one literal per named
    # 38-GATE row 1-17 rule, and requires the owning TAP case to fail. TIMEOUT 55 s is 3x the
    # measured slowest full ladder (plain 8.64 s, sanitized 16.92 s); no existing bound changes.
    set(VS_COMMAND_MUTANT_SANITIZER_ARGUMENT "")
    if(VS_ENABLE_SANITIZERS)
        set(VS_COMMAND_MUTANT_SANITIZER_ARGUMENT --sanitize)
    endif()
    add_test(NAME command_mutant_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/command_mutant_contract.py"
        --work-dir ${CMAKE_CURRENT_BINARY_DIR}
        --compiler /usr/bin/cc
        ${VS_COMMAND_MUTANT_SANITIZER_ARGUMENT})
    set_tests_properties(command_mutant_contract PROPERTIES TIMEOUT 55
        RESOURCE_LOCK vs_build_tree)

    # Phase 32 determinism floor: the tile, audio and interrupt public contracts
    # each run twice in fresh processes; raw stdout and the four digests must
    # match and a one-byte mutation twin must be rejected. Registered with no
    # UNIX or TARGET guard; it writes only its loop image under the build tree.
    add_test(NAME determinism_replay COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/determinism_replay.py"
        --tile-contract $<TARGET_FILE:original_tile_game_contract>
        --tile-fixture "${ORIGINAL_TILE_GAME_FIXTURE_DIR}/program.bin"
        --audio-player $<TARGET_FILE:audio_slot_player>
        --audio-fixture "${AUDIO_GAME_FIXTURE}"
        --interrupt-contract $<TARGET_FILE:profile6_interrupt_contract>
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(determinism_replay PROPERTIES TIMEOUT 60
        RESOURCE_LOCK vs_build_tree)

    # Phase 32 no-mutable-globals and host-symbol lint: the built core archive
    # must define no writable data symbol and the six deterministic core sources
    # must not name a host clock, entropy, thread, atomic or float facility.
    add_test(NAME core_determinism_lint COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/core_determinism_lint.py"
        --archive $<TARGET_FILE:virtuasaturn>
        --source-dir "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(core_determinism_lint PROPERTIES TIMEOUT 15)

    # Phase 32 public fault-history contract: the fixed typed-fault ring and its
    # caller-preserving getter. Registered with no UNIX or TARGET guard.
    add_executable(fault_history_contract tests/fault_history_contract.c)
    target_link_libraries(fault_history_contract PRIVATE virtuasaturn)
    add_test(NAME fault_history_contract COMMAND fault_history_contract)
    set_tests_properties(fault_history_contract PROPERTIES TIMEOUT 10)

    # Phase 32 gated harness self-tests: the launch-guard scan and its file
    # checks run in the headless selection. Registered with no UNIX or TARGET guard.
    add_test(NAME launch_guard_self_test COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/launch_guard_scan.py" --self-test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile6_mutant_contract.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tile_mutant_contract.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/indexed_mutant_contract.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py")
    set_tests_properties(launch_guard_self_test PROPERTIES TIMEOUT 10)

    # Phase 32 process-brake contract: the short STATE digest and archive link, the
    # planning-prose digest exclusion and bookkeeping measurement (through their
    # self-tests), the diagnosis-bounded retry policy and the gate run identity.
    # Registered with no UNIX or TARGET guard; it writes only under its own temp dirs.
    add_test(NAME process_brakes_contract COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/process_brakes_contract.py")
    set_tests_properties(process_brakes_contract PROPERTIES TIMEOUT 10)

    # Phase 33 visible frame artifact (Plan 33-02): the build-tree CLI profile-7
    # PPM and optional profile-5 WAV, the independent comparator and its three
    # typed controls. Every artifact stays under the build tree, is git-ignored
    # and untracked, and is presentation, not correctness. Registered above the
    # last-statement sanitizer block so the fail pattern covers it.
    # Relative runner/contract/fixture paths keep the filtered json-v1 selection
    # under the 64 KiB collector bound; the test working directory is this build dir.
    add_test(NAME headless_frame_artifact COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/headless_frame_record.py"
        --runner ./$<TARGET_FILE_NAME:virtuasaturn-headless>
        --contract ./$<TARGET_FILE_NAME:frame_artifact_contract>
        --fixture fixtures/original-tile-game/program.bin
        --audio-fixture fixtures/audio-four-cell-game/program.bin
        --command-fixture fixtures/original-command-game/program.bin
        --command-vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-command-game/expected-vectors.json"
        --address-error-fixture fixtures/original-address-error/program.bin
        --nbg1-fixture fixtures/original-nbg1-game/program.bin
        --nbg1-vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-nbg1-game/expected-vectors.json"
        --breadth-fixture fixtures/original-vdp1-breadth/program.bin
        --breadth-vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-vdp1-breadth/expected-vectors.json"
        --breadth-oracle "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-vdp1-breadth/oracle.py"
        --work-dir .)
    set_tests_properties(headless_frame_artifact PROPERTIES TIMEOUT 30
        RESOURCE_LOCK vs_build_tree)

    # Phase 43 libretro smoke test: registered only with the optional core
    # target on a Linux host (the version script and Docker recipe are
    # Linux-specific). It is not part of the macOS headless REQUIRED/HEADLESS
    # selection in scripts/check.py; it runs in the pinned Docker build.
    if(VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE)
        # The committed authored demo is the content the smoke test loads. Its
        # digest is pinned in the fixture manifest; a changed binary must be a
        # deliberate, re-recorded change, not an accidental drift.
        set(VS_LIBRETRO_DEMO
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/demo.vsimg")
        # Re-run the digest gate whenever the committed demo changes, so an
        # edit in an existing build tree cannot bypass the configure-time pin.
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_DEMO}")
        set(VS_LIBRETRO_DEMO_SHA256
            "0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42")
        file(SHA256 "${VS_LIBRETRO_DEMO}" VS_LIBRETRO_DEMO_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_DEMO_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_DEMO_SHA256)
            message(FATAL_ERROR
                "demo.vsimg digest mismatch: expected ${VS_LIBRETRO_DEMO_SHA256}, "
                "got ${VS_LIBRETRO_DEMO_ACTUAL_SHA256}")
        endif()

        # The shipped profile-9 command demo is a second committed .vsimg: the
        # smoke test loads it through the selector and proves its visible
        # progress and Right response. Pin its digest with the same
        # configure-depend gate as the profile-5 demo.
        set(VS_LIBRETRO_COMMAND_DEMO
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/command-demo/command-demo.vsimg")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_COMMAND_DEMO}")
        set(VS_LIBRETRO_COMMAND_DEMO_SHA256
            "79505e9c4709822425137d4449ea6b7f7ebf8d671721a8d79e690db6799e20a5")
        file(SHA256 "${VS_LIBRETRO_COMMAND_DEMO}" VS_LIBRETRO_COMMAND_DEMO_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_COMMAND_DEMO_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_COMMAND_DEMO_SHA256)
            message(FATAL_ERROR
                "command-demo.vsimg digest mismatch: expected ${VS_LIBRETRO_COMMAND_DEMO_SHA256}, "
                "got ${VS_LIBRETRO_COMMAND_DEMO_ACTUAL_SHA256}")
        endif()

        # Cross-check the committed admission records at configure time without
        # the sh-elf toolchain (the pinned image does not carry it): the
        # manifest's program digest must match the tracked program.s, and its
        # image digest must match the committed .vsimg. The pin above compares
        # the image only with itself, so it cannot catch a source/manifest/image
        # drift; this gate can, on every configured libretro build.
        set(VS_COMMAND_DEMO_SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/command-demo/program.s")
        set(VS_COMMAND_DEMO_MANIFEST
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/command-demo/manifest.json")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_COMMAND_DEMO_SOURCE}" "${VS_COMMAND_DEMO_MANIFEST}")
        file(SHA256 "${VS_COMMAND_DEMO_SOURCE}" VS_COMMAND_DEMO_SOURCE_ACTUAL_SHA256)
        file(READ "${VS_COMMAND_DEMO_MANIFEST}" VS_COMMAND_DEMO_MANIFEST_JSON)
        string(JSON VS_COMMAND_DEMO_MANIFEST_SOURCE_SHA256 GET
            "${VS_COMMAND_DEMO_MANIFEST_JSON}" source_identity program_sha256)
        string(JSON VS_COMMAND_DEMO_MANIFEST_IMAGE_SHA256 GET
            "${VS_COMMAND_DEMO_MANIFEST_JSON}" memory_contract image_identity program_bin_sha256)
        string(JSON VS_COMMAND_DEMO_MANIFEST_LINKER GET
            "${VS_COMMAND_DEMO_MANIFEST_JSON}" source_identity linker_script)
        string(JSON VS_COMMAND_DEMO_MANIFEST_LINKER_SHA256 GET
            "${VS_COMMAND_DEMO_MANIFEST_JSON}" source_identity linker_script_sha256)
        set(VS_COMMAND_DEMO_LINKER
            "${CMAKE_CURRENT_SOURCE_DIR}/${VS_COMMAND_DEMO_MANIFEST_LINKER}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_COMMAND_DEMO_LINKER}")
        file(SHA256 "${VS_COMMAND_DEMO_LINKER}" VS_COMMAND_DEMO_LINKER_ACTUAL_SHA256)
        if(NOT VS_COMMAND_DEMO_SOURCE_ACTUAL_SHA256 STREQUAL VS_COMMAND_DEMO_MANIFEST_SOURCE_SHA256)
            message(FATAL_ERROR
                "command-demo manifest program_sha256 does not match program.s: "
                "manifest ${VS_COMMAND_DEMO_MANIFEST_SOURCE_SHA256}, "
                "source ${VS_COMMAND_DEMO_SOURCE_ACTUAL_SHA256}")
        endif()
        if(NOT VS_COMMAND_DEMO_LINKER_ACTUAL_SHA256 STREQUAL VS_COMMAND_DEMO_MANIFEST_LINKER_SHA256)
            message(FATAL_ERROR
                "command-demo manifest linker_script_sha256 does not match ${VS_COMMAND_DEMO_MANIFEST_LINKER}: "
                "manifest ${VS_COMMAND_DEMO_MANIFEST_LINKER_SHA256}, "
                "script ${VS_COMMAND_DEMO_LINKER_ACTUAL_SHA256}")
        endif()
        if(NOT VS_LIBRETRO_COMMAND_DEMO_ACTUAL_SHA256 STREQUAL VS_COMMAND_DEMO_MANIFEST_IMAGE_SHA256)
            message(FATAL_ERROR
                "command-demo manifest program_bin_sha256 does not match command-demo.vsimg: "
                "manifest ${VS_COMMAND_DEMO_MANIFEST_IMAGE_SHA256}, "
                "image ${VS_LIBRETRO_COMMAND_DEMO_ACTUAL_SHA256}")
        endif()

        # The shipped profile-11 dual-plane demo is a third committed .vsimg: the
        # smoke test loads it through the selector and proves independent plane
        # scroll and NBG1-only D-pad response. Pin its digest with the same
        # configure-depend gate, then cross-check the tracked source and linker.
        set(VS_LIBRETRO_DUAL_PLANE_DEMO
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/dual-plane-demo/dual-plane-demo.vsimg")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_DUAL_PLANE_DEMO}")
        set(VS_LIBRETRO_DUAL_PLANE_DEMO_SHA256
            "a1b779a4bfabb19a3725a1819fe2bbc8cbf7844ff31f4ad824cf0ffa54388f35")
        file(SHA256 "${VS_LIBRETRO_DUAL_PLANE_DEMO}" VS_LIBRETRO_DUAL_PLANE_DEMO_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_DUAL_PLANE_DEMO_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_DUAL_PLANE_DEMO_SHA256)
            message(FATAL_ERROR
                "dual-plane-demo.vsimg digest mismatch: expected ${VS_LIBRETRO_DUAL_PLANE_DEMO_SHA256}, "
                "got ${VS_LIBRETRO_DUAL_PLANE_DEMO_ACTUAL_SHA256}")
        endif()
        set(VS_DUAL_PLANE_DEMO_SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/dual-plane-demo/program.s")
        set(VS_DUAL_PLANE_DEMO_MANIFEST
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/dual-plane-demo/manifest.json")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_DUAL_PLANE_DEMO_SOURCE}" "${VS_DUAL_PLANE_DEMO_MANIFEST}")
        file(SHA256 "${VS_DUAL_PLANE_DEMO_SOURCE}" VS_DUAL_PLANE_DEMO_SOURCE_ACTUAL_SHA256)
        file(READ "${VS_DUAL_PLANE_DEMO_MANIFEST}" VS_DUAL_PLANE_DEMO_MANIFEST_JSON)
        string(JSON VS_DUAL_PLANE_DEMO_MANIFEST_SOURCE_SHA256 GET
            "${VS_DUAL_PLANE_DEMO_MANIFEST_JSON}" source_identity program_sha256)
        string(JSON VS_DUAL_PLANE_DEMO_MANIFEST_IMAGE_SHA256 GET
            "${VS_DUAL_PLANE_DEMO_MANIFEST_JSON}" memory_contract image_identity program_bin_sha256)
        string(JSON VS_DUAL_PLANE_DEMO_MANIFEST_LINKER GET
            "${VS_DUAL_PLANE_DEMO_MANIFEST_JSON}" source_identity linker_script)
        string(JSON VS_DUAL_PLANE_DEMO_MANIFEST_LINKER_SHA256 GET
            "${VS_DUAL_PLANE_DEMO_MANIFEST_JSON}" source_identity linker_script_sha256)
        set(VS_DUAL_PLANE_DEMO_LINKER
            "${CMAKE_CURRENT_SOURCE_DIR}/${VS_DUAL_PLANE_DEMO_MANIFEST_LINKER}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_DUAL_PLANE_DEMO_LINKER}")
        file(SHA256 "${VS_DUAL_PLANE_DEMO_LINKER}" VS_DUAL_PLANE_DEMO_LINKER_ACTUAL_SHA256)
        if(NOT VS_DUAL_PLANE_DEMO_SOURCE_ACTUAL_SHA256 STREQUAL VS_DUAL_PLANE_DEMO_MANIFEST_SOURCE_SHA256)
            message(FATAL_ERROR
                "dual-plane-demo manifest program_sha256 does not match program.s: "
                "manifest ${VS_DUAL_PLANE_DEMO_MANIFEST_SOURCE_SHA256}, "
                "source ${VS_DUAL_PLANE_DEMO_SOURCE_ACTUAL_SHA256}")
        endif()
        if(NOT VS_DUAL_PLANE_DEMO_LINKER_ACTUAL_SHA256 STREQUAL VS_DUAL_PLANE_DEMO_MANIFEST_LINKER_SHA256)
            message(FATAL_ERROR
                "dual-plane-demo manifest linker_script_sha256 does not match ${VS_DUAL_PLANE_DEMO_MANIFEST_LINKER}: "
                "manifest ${VS_DUAL_PLANE_DEMO_MANIFEST_LINKER_SHA256}, "
                "script ${VS_DUAL_PLANE_DEMO_LINKER_ACTUAL_SHA256}")
        endif()
        if(NOT VS_LIBRETRO_DUAL_PLANE_DEMO_ACTUAL_SHA256 STREQUAL VS_DUAL_PLANE_DEMO_MANIFEST_IMAGE_SHA256)
            message(FATAL_ERROR
                "dual-plane-demo manifest program_bin_sha256 does not match dual-plane-demo.vsimg: "
                "manifest ${VS_DUAL_PLANE_DEMO_MANIFEST_IMAGE_SHA256}, "
                "image ${VS_LIBRETRO_DUAL_PLANE_DEMO_ACTUAL_SHA256}")
        endif()

        # The shipped profile-12 VDP1 breadth demo is a fourth committed
        # .vsimg: the smoke test loads it through the selector and proves the
        # live-CRAM palette rotation behind a one-level JP 2 call / JP 3
        # return list. Pin its digest with the same configure-depend gate,
        # then cross-check the tracked source, linker and manifest three ways.
        set(VS_LIBRETRO_VDP1_BREADTH_DEMO
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp1-breadth-demo/vdp1-breadth-demo.vsimg")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_VDP1_BREADTH_DEMO}")
        set(VS_LIBRETRO_VDP1_BREADTH_DEMO_SHA256
            "06a7369924fea848ce1d5f2abe7d8e7312d10f1200f995b509edd98111db44bd")
        file(SHA256 "${VS_LIBRETRO_VDP1_BREADTH_DEMO}" VS_LIBRETRO_VDP1_BREADTH_DEMO_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_VDP1_BREADTH_DEMO_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_VDP1_BREADTH_DEMO_SHA256)
            message(FATAL_ERROR
                "vdp1-breadth-demo.vsimg digest mismatch: expected ${VS_LIBRETRO_VDP1_BREADTH_DEMO_SHA256}, "
                "got ${VS_LIBRETRO_VDP1_BREADTH_DEMO_ACTUAL_SHA256}")
        endif()
        set(VS_VDP1_BREADTH_DEMO_SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp1-breadth-demo/program.s")
        set(VS_VDP1_BREADTH_DEMO_MANIFEST
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/vdp1-breadth-demo/manifest.json")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_VDP1_BREADTH_DEMO_SOURCE}" "${VS_VDP1_BREADTH_DEMO_MANIFEST}")
        file(SHA256 "${VS_VDP1_BREADTH_DEMO_SOURCE}" VS_VDP1_BREADTH_DEMO_SOURCE_ACTUAL_SHA256)
        file(READ "${VS_VDP1_BREADTH_DEMO_MANIFEST}" VS_VDP1_BREADTH_DEMO_MANIFEST_JSON)
        string(JSON VS_VDP1_BREADTH_DEMO_MANIFEST_SOURCE_SHA256 GET
            "${VS_VDP1_BREADTH_DEMO_MANIFEST_JSON}" source_identity program_sha256)
        string(JSON VS_VDP1_BREADTH_DEMO_MANIFEST_IMAGE_SHA256 GET
            "${VS_VDP1_BREADTH_DEMO_MANIFEST_JSON}" memory_contract image_identity program_bin_sha256)
        string(JSON VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER GET
            "${VS_VDP1_BREADTH_DEMO_MANIFEST_JSON}" source_identity linker_script)
        string(JSON VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER_SHA256 GET
            "${VS_VDP1_BREADTH_DEMO_MANIFEST_JSON}" source_identity linker_script_sha256)
        set(VS_VDP1_BREADTH_DEMO_LINKER
            "${CMAKE_CURRENT_SOURCE_DIR}/${VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_VDP1_BREADTH_DEMO_LINKER}")
        file(SHA256 "${VS_VDP1_BREADTH_DEMO_LINKER}" VS_VDP1_BREADTH_DEMO_LINKER_ACTUAL_SHA256)
        if(NOT VS_VDP1_BREADTH_DEMO_SOURCE_ACTUAL_SHA256 STREQUAL VS_VDP1_BREADTH_DEMO_MANIFEST_SOURCE_SHA256)
            message(FATAL_ERROR
                "vdp1-breadth-demo manifest program_sha256 does not match program.s: "
                "manifest ${VS_VDP1_BREADTH_DEMO_MANIFEST_SOURCE_SHA256}, "
                "source ${VS_VDP1_BREADTH_DEMO_SOURCE_ACTUAL_SHA256}")
        endif()
        if(NOT VS_VDP1_BREADTH_DEMO_LINKER_ACTUAL_SHA256 STREQUAL VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER_SHA256)
            message(FATAL_ERROR
                "vdp1-breadth-demo manifest linker_script_sha256 does not match ${VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER}: "
                "manifest ${VS_VDP1_BREADTH_DEMO_MANIFEST_LINKER_SHA256}, "
                "script ${VS_VDP1_BREADTH_DEMO_LINKER_ACTUAL_SHA256}")
        endif()
        if(NOT VS_LIBRETRO_VDP1_BREADTH_DEMO_ACTUAL_SHA256 STREQUAL VS_VDP1_BREADTH_DEMO_MANIFEST_IMAGE_SHA256)
            message(FATAL_ERROR
                "vdp1-breadth-demo manifest program_bin_sha256 does not match vdp1-breadth-demo.vsimg: "
                "manifest ${VS_VDP1_BREADTH_DEMO_MANIFEST_IMAGE_SHA256}, "
                "image ${VS_LIBRETRO_VDP1_BREADTH_DEMO_ACTUAL_SHA256}")
        endif()

        # The committed 16-frame WAV is the audio reference: the smoke test
        # drives the same sequence through the core and compares the submitted
        # PCM bit for bit. Pin the digest so a changed binary is a deliberate,
        # re-recorded change, not an accidental drift.
        set(VS_LIBRETRO_WAV
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/reference-16-frame.wav")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_WAV}")
        set(VS_LIBRETRO_WAV_SHA256
            "fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5")
        file(SHA256 "${VS_LIBRETRO_WAV}" VS_LIBRETRO_WAV_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_WAV_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_WAV_SHA256)
            message(FATAL_ERROR
                "reference-16-frame.wav digest mismatch: expected ${VS_LIBRETRO_WAV_SHA256}, "
                "got ${VS_LIBRETRO_WAV_ACTUAL_SHA256}")
        endif()

        # The committed core metadata is the declaration the smoke test holds the
        # runtime returns to: a bounded read asserts the unsupported capabilities
        # stay declared unavailable rather than faked.
        set(VS_LIBRETRO_INFO
            "${CMAKE_CURRENT_SOURCE_DIR}/virtuasaturn_libretro.info")

        add_executable(libretro_smoke tests/libretro_smoke.c)
        target_include_directories(libretro_smoke SYSTEM PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libretro")
        # Link the in-repo machine so the smoke test can advance an independent
        # lockstep reference instance. The core's own vs_* symbols stay hidden.
        target_link_libraries(libretro_smoke PRIVATE ${CMAKE_DL_LIBS} virtuasaturn)
        add_dependencies(libretro_smoke virtuasaturn_libretro)
        add_test(NAME libretro_smoke COMMAND libretro_smoke
            $<TARGET_FILE:virtuasaturn_libretro> "${VS_LIBRETRO_DEMO}" "${VS_LIBRETRO_WAV}"
            "${VS_LIBRETRO_INFO}" --demo9 "${VS_LIBRETRO_COMMAND_DEMO}"
            --demo11 "${VS_LIBRETRO_DUAL_PLANE_DEMO}"
            --demo12 "${VS_LIBRETRO_VDP1_BREADTH_DEMO}")
        set_tests_properties(libretro_smoke PROPERTIES TIMEOUT 300)

        # Phase 45 no-wall-clock scan: src/libretro.c must take every timestamp
        # from the machine's synthetic tick counter. The scan self-tests itself
        # on every invocation, then rejects sleep, clock, clock-header and C11
        # timespec_get use.
        add_test(NAME libretro_determinism_scan COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/libretro_determinism_scan.py"
            --source "${CMAKE_CURRENT_SOURCE_DIR}/src/libretro.c")
        set_tests_properties(libretro_determinism_scan PROPERTIES TIMEOUT 15)
    endif()

    # Last statements of this block (D-09): registrations added later must go above them. A sanitizer report
    # in a test's output fails the test whatever its exit code. Patterns match report lines only, never this text.
    get_directory_property(VS_ALL_TESTS TESTS)
    set_tests_properties(${VS_ALL_TESTS} PROPERTIES FAIL_REGULAR_EXPRESSION
        ":[0-9]+:[0-9]+: runtime error: ;==[0-9]+==ERROR: [A-Za-z]*Sanitizer;SUMMARY: [A-Za-z]*Sanitizer:")
endif()
