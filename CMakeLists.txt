cmake_minimum_required(VERSION 3.10)
project(BREPViewer)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ========== 1. 配置 Qt ==========
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# macOS 26+ (Tahoe) SDK 已移除 AGL，禁止 Qt/OpenGL 链接 AGL 以免 ld 报错
if(APPLE)
  set(WrapOpenGL_AGL "" CACHE STRING "" FORCE)
endif()
find_package(Qt6 REQUIRED COMPONENTS Core Widgets OpenGL OpenGLWidgets)
set(QT_VERSION_MAJOR 6)
message(STATUS "使用 Qt6")

# ========== 2. 配置 OpenCASCADE ==========
set(OCC_DIR "/opt/homebrew/opt/opencascade")
set(OCC_INCLUDE_DIR "${OCC_DIR}/include/opencascade")
set(OCC_LIBRARY_DIR "${OCC_DIR}/lib")

# 检查OpenCASCADE路径是否存在
if(NOT EXISTS ${OCC_INCLUDE_DIR}/Standard_Handle.hxx)
    set(OCC_INCLUDE_DIR "${OCC_DIR}/include")
    if(NOT EXISTS ${OCC_INCLUDE_DIR}/Standard_Handle.hxx)
        message(FATAL_ERROR "找不到OpenCASCADE头文件 Standard_Handle.hxx！请检查：\n1. 是否已通过 'brew install opencascade' 安装。\n2. 尝试的路径: ${OCC_INCLUDE_DIR}")
    endif()
endif()

message(STATUS "找到OpenCASCADE头文件路径: ${OCC_INCLUDE_DIR}")

# ========== 3. 源文件列表 ==========
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/GeometryViewer.cpp
    src/GeometryOpenGLWidget.cpp
    src/GeometryReader.cpp
    src/FaceListWidget.cpp
    src/BoundaryCondition.cpp
    src/ObjReader.cpp
    src/MeshReaderRegistry.cpp
    src/PostProcessViewer.cpp
)

set(HEADERS
    include/MainWindow.h
    include/GeometryViewer.h
    include/GeometryOpenGLWidget.h
    include/GeometryReader.h
    include/FaceListWidget.h
    include/BoundaryCondition.h
    include/PostProcessMesh.h
    include/IMeshReader.h
    include/ObjReader.h
    include/MeshReaderRegistry.h
    include/PostProcessCamera.h
    include/PostProcessViewer.h
)

# ========== 5. 创建可执行文件 ==========
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 后处理 shader 复制到运行目录
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/shaders)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/postprocess.vert
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/postprocess.frag
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/geometry.vert
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/geometry.frag
    ${CMAKE_BINARY_DIR}/bin/shaders/
)

# ========== 6. 设置包含目录 ==========
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OCC_INCLUDE_DIR}
)

# 链接 Qt6（3D 显示由 OpenGL 负责）
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

# ========== 7. 链接 OpenCASCADE ==========
# 使用find_library自动查找库文件
find_library(OCC_TKernel TKernel PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKBRep TKBRep PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKMath TKMath PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKDESTEP TKDESTEP PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKMesh TKMesh PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKG3d TKG3d PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKG2d TKG2d PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKGeomBase TKGeomBase PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKGeomAlgo TKGeomAlgo PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
# TKBnd可能不存在，使用可选查找
find_library(OCC_TKBnd TKBnd PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
if(NOT OCC_TKBnd)
    message(STATUS "TKBnd库未找到，跳过")
endif()
find_library(OCC_TKTopAlgo TKTopAlgo PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKPrim TKPrim PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKXSBase TKXSBase PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)
find_library(OCC_TKExpress TKExpress PATHS ${OCC_LIBRARY_DIR} NO_DEFAULT_PATH)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OCC_TKernel}
    ${OCC_TKBRep}
    ${OCC_TKMath}
    ${OCC_TKDESTEP}
    ${OCC_TKXSBase}
    ${OCC_TKExpress}
    ${OCC_TKMesh}
    ${OCC_TKG3d}
    ${OCC_TKG2d}
    ${OCC_TKGeomBase}
    ${OCC_TKGeomAlgo}
    ${OCC_TKTopAlgo}
    ${OCC_TKPrim}
)

# 可选链接TKBnd
if(OCC_TKBnd)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${OCC_TKBnd})
endif()

# Qt6 与 VTK 共用同一 Qt 版本，避免链接冲突

# macOS 26+ (Tahoe) 已移除系统 AGL.framework，使用项目内 stub 通过链接
if(APPLE)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/AGL.framework/AGL")
    target_link_options(${PROJECT_NAME} PRIVATE "-F${CMAKE_CURRENT_SOURCE_DIR}")
  endif()
endif()

# ========== 8. 打印配置摘要 ==========
message(STATUS "配置摘要:")
message(STATUS "  - Qt版本: ${QT_VERSION_MAJOR}")
message(STATUS "  - OpenCASCADE 路径: ${OCC_DIR}")
message(STATUS "  - 3D 渲染: OpenGL")
