cmake_minimum_required(VERSION 3.20)
project(NexGear CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()
add_executable(test_logic tests/test_logic.cpp)
target_include_directories(test_logic PRIVATE src/core external/nlohmann)
add_test(NAME logic COMMAND test_logic)

if(WIN32)
  set(I external/imgui)
  add_executable(NexGear WIN32
    src/main.cpp src/core/DeviceManager.cpp src/core/InputEngine.cpp src/core/ProfileManager.cpp
    src/platform/TrayIcon.cpp src/ui/Theme.cpp src/ui/MainWindow.cpp src/ui/InputTester.cpp src/ui/OsdOverlay.cpp src/ui/Textures.cpp
    src/resources.rc
    ${I}/imgui.cpp ${I}/imgui_draw.cpp ${I}/imgui_tables.cpp ${I}/imgui_widgets.cpp
    ${I}/backends/imgui_impl_win32.cpp ${I}/backends/imgui_impl_dx11.cpp ${I}/misc/imgui_stdlib.cpp)
  target_include_directories(NexGear PRIVATE src/core external/nlohmann ${I} ${I}/backends ${I}/misc)
  target_compile_definitions(NexGear PRIVATE UNICODE _UNICODE NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(NexGear PRIVATE d3d11 dxgi d3dcompiler dwmapi comdlg32 shell32 advapi32 shlwapi windowscodecs ole32)
  if(MSVC)
    target_compile_options(NexGear PRIVATE /utf-8)
  else()
    target_link_options(NexGear PRIVATE -municode -static)
  endif()

  # Copy assets folder to build directory
  add_custom_command(TARGET NexGear POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:NexGear>/assets
    COMMENT "Copying assets folder to build directory"
    VERBATIM
  )
endif()
