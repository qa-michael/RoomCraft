cmake_minimum_required(VERSION 3.24)
project(RoomCraft VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options($<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/utf-8>)
include(FetchContent)
include(CTest)

set(GLM_BUILD_LIBRARY OFF CACHE BOOL "")
set(GLM_BUILD_TESTS OFF CACHE BOOL "")
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(glm URL https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1 URL_HASH SHA256=9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c)
FetchContent_Declare(json URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.11.3 URL_HASH SHA256=0d8ef5af7f9794e3263480193c491549b2ba6cc74bb018906202ada498a79406)
FetchContent_Declare(tinyobj URL https://codeload.github.com/tinyobjloader/tinyobjloader/tar.gz/refs/tags/v2.0.0rc13 URL_HASH SHA256=0feb92b838f8ce4aa6eb0ccc32dff30cb64a891e0ec3bde837fca49c78d44334 SOURCE_SUBDIR unused)
FetchContent_MakeAvailable(glm json tinyobj)

add_library(roomcraft_core STATIC
    src/scene/Scene.cpp
    src/scene/Transform.cpp
    src/persistence/ProjectSerializer.cpp
    src/rendering/ModelData.cpp
    src/camera/Camera.cpp
    src/interaction/RayCasting.cpp
    src/interaction/SelectionManager.cpp
    src/interaction/ObjectManipulator.cpp)
target_include_directories(roomcraft_core PUBLIC include)
target_include_directories(roomcraft_core SYSTEM PRIVATE ${tinyobj_SOURCE_DIR})
target_link_libraries(roomcraft_core PUBLIC glm::glm PRIVATE nlohmann_json::nlohmann_json)

option(ROOMCRAFT_BUILD_EDITOR "Build the GLFW/OpenGL desktop editor" ON)
if(ROOMCRAFT_BUILD_EDITOR)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "")
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "")
    set(GLFW_INSTALL OFF CACHE BOOL "")
    FetchContent_Declare(glfw URL https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4 URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01)
    FetchContent_Declare(glad URL https://codeload.github.com/Dav1dde/glad/tar.gz/refs/tags/v2.0.8 URL_HASH SHA256=44f06f9195427c7017f5028d0894f57eb216b0a8f7c4eda7ce883732aeb2d0fc SOURCE_SUBDIR cmake)
    FetchContent_Declare(imgui URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.91.9b URL_HASH SHA256=8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb)
    FetchContent_Declare(stb URL https://codeload.github.com/nothings/stb/tar.gz/f0569113c93ad095470c54bf34a17b36646bbbb5 URL_HASH SHA256=4d05c96640ae3a8cbdafdad8d344b50ce610802f78aee80154acdb8e266282e0)
    FetchContent_MakeAvailable(glfw glad imgui stb)
    glad_add_library(roomcraft_gl STATIC REPRODUCIBLE API gl:core=4.1 EXTENSIONS NONE)

    add_library(roomcraft_imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
    target_include_directories(roomcraft_imgui PUBLIC ${imgui_SOURCE_DIR})
    target_link_libraries(roomcraft_imgui PUBLIC glfw)
    target_compile_definitions(roomcraft_imgui PUBLIC GLFW_INCLUDE_NONE)
    add_library(roomcraft_rendering STATIC
        src/core/Window.cpp
        src/rendering/Shader.cpp
        src/rendering/Mesh.cpp
        src/rendering/Model.cpp
        src/rendering/Texture.cpp
        src/rendering/ShadowMap.cpp
        src/rendering/RenderTarget.cpp
        src/rendering/Renderer.cpp)
    target_include_directories(roomcraft_rendering SYSTEM PRIVATE ${stb_SOURCE_DIR})
    target_link_libraries(roomcraft_rendering PUBLIC roomcraft_gl roomcraft_core PRIVATE glfw)
    target_compile_definitions(roomcraft_rendering PRIVATE GLFW_INCLUDE_NONE)

    add_executable(RoomCraft src/main.cpp src/core/Application.cpp src/core/Input.cpp src/ui/EditorUI.cpp)
    target_link_libraries(RoomCraft PRIVATE roomcraft_imgui roomcraft_rendering)
    target_compile_definitions(RoomCraft PRIVATE
        ROOMCRAFT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
        ROOMCRAFT_FALLBACK_FONT="${imgui_SOURCE_DIR}/misc/fonts/Roboto-Medium.ttf")
    install(TARGETS RoomCraft RUNTIME DESTINATION .)
    install(DIRECTORY assets shaders examples DESTINATION .)
    install(FILES ${imgui_SOURCE_DIR}/misc/fonts/Roboto-Medium.ttf DESTINATION assets/fonts)
endif()

if(BUILD_TESTING)
    add_executable(roomcraft_core_tests tests/core_tests.cpp)
    target_link_libraries(roomcraft_core_tests PRIVATE roomcraft_core nlohmann_json::nlohmann_json)
    target_compile_definitions(roomcraft_core_tests PRIVATE ROOMCRAFT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME roomcraft_core COMMAND roomcraft_core_tests)

    option(ROOMCRAFT_TEST_OPENGL "Register tests requiring an OpenGL desktop session" OFF)
    if(ROOMCRAFT_BUILD_EDITOR AND ROOMCRAFT_TEST_OPENGL)
        add_executable(roomcraft_render_tests tests/render_tests.cpp)
        target_link_libraries(roomcraft_render_tests PRIVATE roomcraft_rendering)
        target_compile_definitions(roomcraft_render_tests PRIVATE ROOMCRAFT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME roomcraft_rendering COMMAND roomcraft_render_tests)
        set_tests_properties(roomcraft_rendering PROPERTIES TIMEOUT 45)
    endif()
endif()
