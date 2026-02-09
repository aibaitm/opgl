cmake_minimum_required(VERSION 3.15)
project(OpenGLLearning)

# 使用MSVC特定的设置
if(MSVC)
    # 设置字符集为Unicode
    add_compile_options(/utf-8)
endif()

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录到 output/bin 文件夹
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/bin)

# vcpkg安装目录
set(VCPKG_DIR ${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows)
# 添加vcpkg的CMake配置路径
list(APPEND CMAKE_PREFIX_PATH ${VCPKG_DIR}/share)

# 查找依赖包
find_package(assimp CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(OpenEXR CONFIG REQUIRED)

# 可执行文件
add_executable(opengl_app src/main.cpp src/shader.cpp src/model.cpp)

# 包含目录
target_include_directories(opengl_app PRIVATE
    ${VCPKG_DIR}/include
    ${CMAKE_SOURCE_DIR}/include
)

# 链接库
target_link_libraries(opengl_app
    glfw
    GLEW::GLEW
    opengl32.lib
    assimp::assimp
    OpenEXR::OpenEXR
    glm::glm
    imgui::imgui
)

# 复制DLL和资源（Windows）
if(WIN32)
    set(OUTPUT_BIN_DIR ${CMAKE_SOURCE_DIR}/output/bin)
    set(OUTPUT_RESOURCES_DIR ${CMAKE_SOURCE_DIR}/output/resources)

    add_custom_command(TARGET opengl_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTPUT_RESOURCES_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/glfw3.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/glew32d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/assimp-vc145-mtd.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/draco.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/zlibd1.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/minizip.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/pugixml.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/poly2tri.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/kubazip.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/Iex-3_4_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/IlmThread-3_4_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/Imath-3_2_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/OpenEXR-3_4_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/OpenEXRCore-3_4_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/OpenEXRUtil-3_4_d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/deflate.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VCPKG_DIR}/debug/bin/openjph.0.26d.dll ${OUTPUT_BIN_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${OUTPUT_RESOURCES_DIR}
        COMMENT "Copying Debug DLLs and resources to output directory"
    )
endif()