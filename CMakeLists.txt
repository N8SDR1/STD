# Copyright (C) 2026 Rick Langford (N8SDR)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# STD — Shift, Tone, Decode
# Qt 6 Widgets. Debian/Ubuntu package: qt6-base-dev

cmake_minimum_required(VERSION 3.21)

project(STD
  VERSION 0.1.28
  DESCRIPTION "STD — Shift, Tone, Decode"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# This machine has MinGW and MSVC kits side by side. STD links the MSVC
# kit only. A MinGW Qt on PATH must not win find_package or windeployqt.
if(WIN32 AND EXISTS "C:/Qt/6.11.1/msvc2022_64/lib/cmake/Qt6/Qt6Config.cmake")
  list(PREPEND CMAKE_PREFIX_PATH "C:/Qt/6.11.1/msvc2022_64")
endif()

find_package(Qt6 6.2 QUIET COMPONENTS Widgets)
if(NOT Qt6Widgets_FOUND)
  message(FATAL_ERROR
    "Qt 6 Widgets was not found, so STD cannot be configured.\n"
    "Install the Qt 6 Widgets development package and re-run cmake.\n"
    "  Debian/Ubuntu:  sudo apt install qt6-base-dev\n"
    "  Fedora:         sudo dnf install qt6-qtbase-devel\n"
    "  Arch:           sudo pacman -S qt6-base\n"
    "If Qt is installed outside the default prefix, set Qt6_DIR to the\n"
    "directory that contains Qt6Config.cmake.")
endif()

find_package(Qt6 6.2 QUIET COMPONENTS Network)
if(NOT Qt6Network_FOUND)
  message(FATAL_ERROR
    "Qt 6 Network was not found, so STD cannot reach a logger.\n"
    "Install the Qt 6 base development package and re-run cmake.")
endif()

find_package(Qt6 6.2 QUIET COMPONENTS GuiPrivate)
if(NOT Qt6GuiPrivate_FOUND)
  message(FATAL_ERROR
    "Qt 6 Gui private headers were not found, so the waterfall cannot use Vulkan or Direct3D.\n"
    "Install the Qt 6 base development package and re-run cmake.")
endif()

find_package(Qt6 6.2 QUIET COMPONENTS WebSockets)
if(NOT Qt6WebSockets_FOUND)
  message(FATAL_ERROR
    "Qt 6 WebSockets was not found, so STD cannot open a TCI socket.\n"
    "Install the Qt 6 WebSockets development package and re-run cmake.\n"
    "  Debian/Ubuntu:  sudo apt install qt6-websockets-dev\n"
    "  Fedora:         sudo dnf install qt6-qtwebsockets-devel\n"
    "Do not install a second Qt kit if 6.2 or newer is already present.\n"
    "Point Qt6_DIR at that kit's lib/cmake/Qt6 directory.")
endif()

qt_standard_project_setup()

qt_add_executable(std
  WIN32
  src/main.cpp
  src/MainWindow.cpp
  src/MainWindowJs8.cpp
  src/MainWindowWefax.cpp
    src/MainWindowQso.cpp
  src/MainWindowSpeech.cpp
  src/MainWindowWeather.cpp
  src/MainWindowLookup.cpp
  src/MaEngine.cpp
  src/MaEngine.h
  src/MainWindow.h
  src/WaterfallWidget.cpp
  src/WaterfallWidget.h
  src/MskPingDisplay.cpp
  src/MskPingDisplay.h
  src/WaterfallGpu.cpp
  src/WaterfallGpu.h
  src/ModeProfile.cpp
  src/ModeProfile.h
  src/Ft8Decode.cpp
  src/Ft8Decode.h
  src/StatusStrip.cpp
  src/StatusStrip.h
  src/TciClient.cpp
  src/TciClient.h
  src/TxWave.cpp
  src/TxWave.h
  src/LiveTx.h
  src/speech/SpeechReader.cpp
  src/speech/SpeechReader.h
  src/speech/SpeechInput.cpp
  src/speech/SpeechModel.cpp
  src/speech/SpeechRecognizer.cpp
  src/speech/SpeechInput.h
  src/speech/SpeechModel.h
  src/speech/SpeechRecognizer.h
  src/QsoLog.cpp
  src/QsoCapture.cpp
  src/QsoCapture.h
  src/Callbook.cpp
  src/Callbook.h
  src/QsoLog.h
  src/StationFiles.cpp
  src/StationFiles.h
  src/MacroFile.cpp
  src/ContestMode.cpp
  src/MainWindowContest.cpp
  src/MacroFile.h
  src/hell/HellEngine.cpp
  src/hell/HellEngine.h
  src/hell/HellRaster.cpp
  src/hell/HellRaster.h
  src/hell/fldigi/filters.cxx
  src/hell/fldigi/fftfilt.cxx
  src/rtty/RttyModem.cpp
  src/rtty/RttyModem.h
  src/psk/PskModem.cpp
  src/psk/PskModem.h
  src/wefax/WefaxModem.cpp
  src/wefax/WefaxModem.h
  src/sstv/SstvModem.cpp
  src/sstv/SstvModem.h
  src/sstv/SstvPanel.cpp
  src/sstv/SstvPanel.h
  src/sstv/SstvTxPanel.cpp
  src/sstv/SstvTxPanel.h
  src/sstv/SstvTemplate.cpp
  src/sstv/SstvTemplate.h
  src/sstv/SstvTemplateEditor.cpp
  src/sstv/SstvTemplateEditor.h
  src/olivia/OliviaModem.cpp
  src/olivia/OliviaModem.h
  src/mfsk/MfskModem.cpp
  src/mfsk/MfskModem.h
  src/dominoex/DominoModem.cpp
  src/dominoex/DominoModem.h
  src/thor/ThorModem.cpp
  src/thor/ThorModem.h
  src/mt63/Mt63Modem.cpp
  src/mt63/Mt63Modem.h
  src/js8/Js8Modem.cpp
  src/js8/Js8Modem.h
  src/wspr/WsprModem.cpp
  src/wspr/WsprModem.h
  src/rade/RadeScreen.cpp
  src/rade/RadeScreen.h
  src/rade/StationMap.cpp
  src/rade/StationMap.h
  src/rade/RadeMeters.cpp
  src/rade/RadeMeters.h
  src/rade/RadeLink.cpp
  src/rade/RadeLink.h
  src/rade/RadeSpeaker.cpp
  src/rade/RadeSpeaker.h
  src/rade/RateConvert.h
  src/MainWindowRade.cpp
  # librade + Opus FARGAN are the cdecl shim std_rade.dll, built by
  # scripts/build_rade_shim.sh. The only source is
  # https://github.com/freedv/rade_c at
  # v2.0.0, 9d7a950dd6139d3a054a57a98aa19fae52471f6c, with the callsign text code
  # of https://github.com/freedv/freedv-backend v2.0.0 in src/rade/freedv, and
  # RNNoise from https://github.com/freedv/rnnoise at
  # 8b12912d0e4a4503ca7d83fd1111f00f7e8298e8 (scripts/build_rnnoise.sh).
  # The weight objects are not compiled into this MSVC target.
  src/qrv/QrvProtocol.cpp
  src/qrv/QrvProtocol.h
  src/qrv/QrvClient.cpp
  src/qrv/QrvClient.h
  src/spot/PskReporter.cpp
  src/spot/PskReporter.h
  src/spot/WsprNet.cpp
  src/spot/WsprNet.h
  src/spot/FreeDvReporter.cpp
  src/spot/FreeDvReporter.h
  src/UpdateChecker.cpp
  src/WxFeed.cpp
  src/WxFeed.h
  src/DxpedFeed.cpp
  src/DxpedFeed.h
  src/DxpedPanel.cpp
  src/DxpedPanel.h
  src/HotList.cpp
  src/HotList.h
  src/HotListView.cpp
  src/HotListView.h
  src/SpotWatch.cpp
  src/SpotWatch.h
  src/ClockCheck.cpp
  src/ClockCheck.h
  src/TimeCheck.cpp
  src/TimeCheck.h
  src/SignalCount.cpp
  src/SignalCount.h
  src/Needed.cpp
  src/Needed.h
  src/LoggerFeed.cpp
  src/LoggerFeed.h
  src/HeardWatch.cpp
  src/HeardWatch.h
  src/UpdateChecker.h
  src/mt63/fldigi/dsp.cxx
  src/mt63/fldigi/mt63base.cxx
  resources/resources.qrc
  src/std.rc
)

# Windows subsystem, and the capsule in src/std.rc is the executable icon.
set_target_properties(std PROPERTIES WIN32_EXECUTABLE TRUE)

# A development copy keeps its own settings and AppData folder (STD-dev), so it
# can run next to the installed STD without changing that copy's setup.
option(STD_DEV_PROFILE "Build a development copy with its own settings" OFF)
if(STD_DEV_PROFILE)
  set(STD_APP_NAME "STD-dev")
else()
  set(STD_APP_NAME "STD")
endif()

target_compile_definitions(std PRIVATE
  STD_APP_NAME="${STD_APP_NAME}"
  STD_VERSION="${PROJECT_VERSION}"
  STD_REPO_OWNER="N8SDR1"
  STD_REPO_NAME="STD")
target_include_directories(std PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/src/hell/fldigi"
  "${CMAKE_SOURCE_DIR}/src/mt63/fldigi")

target_link_libraries(std PRIVATE Qt6::Widgets Qt6::GuiPrivate Qt6::Network Qt6::WebSockets)
if(WIN32)
  # Windows voices for the receive read-back.
  target_link_libraries(std PRIVATE sapi ole32 dbghelp)
endif()

# Speech to text: whisper.cpp (MIT), a pinned release checked by hash and
# linked into std.exe. CPU only, built for AVX2 processors (2013 and later)
# so the program runs on other PCs, not just the build machine. The model
# itself is never shipped; the operator downloads one in Options, Speech.
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "")
set(WHISPER_BUILD_TESTS OFF CACHE INTERNAL "")
set(WHISPER_BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(WHISPER_BUILD_SERVER OFF CACHE INTERNAL "")
set(WHISPER_ALL_WARNINGS OFF CACHE INTERNAL "")
set(GGML_NATIVE OFF CACHE INTERNAL "")
set(GGML_AVX ON CACHE INTERNAL "")
set(GGML_AVX2 ON CACHE INTERNAL "")
set(GGML_FMA ON CACHE INTERNAL "")
set(GGML_F16C ON CACHE INTERNAL "")
set(GGML_OPENMP OFF CACHE INTERNAL "")
set(GGML_BLAS OFF CACHE INTERNAL "")
set(GGML_CUDA OFF CACHE INTERNAL "")
set(GGML_VULKAN OFF CACHE INTERNAL "")
FetchContent_Declare(whisper
  URL https://github.com/ggml-org/whisper.cpp/archive/refs/tags/v1.9.5.tar.gz
  URL_HASH SHA256=ff1a9053feb509ff9d7729703355541ae9690073a6b1c40eb692c962e0dc1720
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(whisper)
target_link_libraries(std PRIVATE whisper)

if(WIN32)
  set(FT8_DLL "${CMAKE_BINARY_DIR}/ft8dec.dll")
  add_custom_command(
    OUTPUT "${FT8_DLL}"
    COMMAND "${CMAKE_COMMAND}" -DSCRIPT=${CMAKE_SOURCE_DIR}/src/ft8/build_ft8dec.cmd -DOUT=${CMAKE_BINARY_DIR} -P ${CMAKE_SOURCE_DIR}/src/ft8/run_ft8dec.cmake
    DEPENDS
      "${CMAKE_SOURCE_DIR}/src/ft8/build_ft8dec.cmd"
      "${CMAKE_SOURCE_DIR}/src/ft8/run_ft8dec.cmake"
      "${CMAKE_SOURCE_DIR}/src/ft8/invoke_ft8dec.ps1"
      "${CMAKE_SOURCE_DIR}/src/ft8/ft8_bridge.cpp"
      "${CMAKE_SOURCE_DIR}/src/ft8/ft8_api.h"
      "${CMAKE_SOURCE_DIR}/src/ft8/decoderms_ft8.h"
      "${CMAKE_SOURCE_DIR}/src/ft8/decoderms_jt65.h"
      "${CMAKE_SOURCE_DIR}/src/ft8/jt65_bridge.cpp"
      "${CMAKE_SOURCE_DIR}/src/ft8/patch_unpack_text.py"
      "${CMAKE_SOURCE_DIR}/src/ft8/patch_standard_call.py"
      "${CMAKE_SOURCE_DIR}/src/ft8/patch_false_decode.py"
      "${CMAKE_SOURCE_DIR}/src/ft8/qt6_compat.h"
      "${CMAKE_SOURCE_DIR}/src/ft8/patch_qt_import.py"
      "${CMAKE_SOURCE_DIR}/src/ft8/patch_moc_undef.py"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderft8.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderft8var.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderft4.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGenFt4/gen_ft4.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderft2.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGenFt2/gen_ft2.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderpom.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderjt65.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decoderq65.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGen65/gen65.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGenQ65/gen_q65.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGenQ65/q65_subs.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decodermsk144.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvDecoderMs/decodermsk40.cpp"
      "${CMAKE_SOURCE_DIR}/../MSHV/src/HvMsPlayer/libsound/HvGenMsk/genmesage_msk.cpp"
      "${CMAKE_SOURCE_DIR}/src/ft8/decoderms_msk.h"
      "${CMAKE_SOURCE_DIR}/src/ft8/msk_bridge.cpp"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Building the MSHV FT8, FT4, FT2, JT65, Q65, and MSK144 decoder"
    VERBATIM)
  add_custom_target(ft8dec DEPENDS "${FT8_DLL}")
  add_dependencies(std ft8dec)

  # MinGW cdecl shim around the pinned rade_c build. MSVC loads it at run time.
  set(RADE_SHIM_DLL "${CMAKE_BINARY_DIR}/std_rade.dll")
  add_custom_command(
    OUTPUT "${RADE_SHIM_DLL}" "${CMAKE_BINARY_DIR}/librade.dll"
    COMMAND "C:/msys64/usr/bin/bash.exe"
            "${CMAKE_SOURCE_DIR}/scripts/build_rade_shim.sh"
            "${CMAKE_BINARY_DIR}"
            "${CMAKE_SOURCE_DIR}/src/rade/std_rade_shim.c"
    DEPENDS
      "${CMAKE_SOURCE_DIR}/src/rade/std_rade_shim.c"
      "${CMAKE_SOURCE_DIR}/src/rade/std_rade_hra.h"
      "${CMAKE_SOURCE_DIR}/src/rade/freedv/rade_text.cpp"
      "${CMAKE_SOURCE_DIR}/src/rade/freedv/rade_text.h"
      "${CMAKE_SOURCE_DIR}/src/rade/freedv/rade_text_host.h"
      "${CMAKE_SOURCE_DIR}/src/rade/freedv/ldpc_code.h"
      "${CMAKE_SOURCE_DIR}/src/rade/freedv/HRA_56_56.h"
      "${CMAKE_SOURCE_DIR}/scripts/build_rade_shim.sh"
      "${CMAKE_SOURCE_DIR}/scripts/build_rnnoise.sh"
      "${CMAKE_SOURCE_DIR}/scripts/rade_shim_check.c"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Linking librade for RADE"
    VERBATIM)
  add_custom_target(rade_shim DEPENDS "${RADE_SHIM_DLL}")
  add_dependencies(std rade_shim)
endif()

if(MSVC)
  target_compile_options(std PRIVATE /W4)
  set_source_files_properties(
    src/hell/fldigi/filters.cxx
    src/hell/fldigi/fftfilt.cxx
    src/mt63/fldigi/dsp.cxx
    src/mt63/fldigi/mt63base.cxx
    PROPERTIES COMPILE_OPTIONS "/W1")
else()
  target_compile_options(std PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Deploy from the same kit CMake configured (Qt6::qmake's directory).
# NO_DEFAULT_PATH keeps a MinGW windeployqt on PATH from being chosen.
if(WIN32)
  get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
  get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
  find_program(WINDEPLOYQT_EXE windeployqt HINTS "${_qt_bin_dir}" NO_DEFAULT_PATH)
  if(WINDEPLOYQT_EXE)
    add_custom_command(TARGET std POST_BUILD
      COMMAND "${WINDEPLOYQT_EXE}"
        --no-translations
        "$<TARGET_FILE:std>"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_qt_bin_dir}/../plugins/platforms/qoffscreen.dll"
        "$<TARGET_FILE_DIR:std>/platforms/qoffscreen.dll"
      COMMENT "windeployqt from ${_qt_bin_dir}"
      VERBATIM)
  endif()
endif()

install(TARGETS std RUNTIME DESTINATION bin)
