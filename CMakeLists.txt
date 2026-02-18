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
# 使用 Qt6（Homebrew VTK 的 GUISupportQt 依赖 Qt6，须与 VTK 一致）
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
set(QT_VERSION_MAJOR 6)
message(STATUS "使用 Qt6（与 VTK GUISupportQt 一致）")

# ========== VTK (替代 OpenGL 用于 3D 显示) ==========
# macOS: brew install vtk 后可用；若未找到可设置 VTK_DIR 或 CMAKE_PREFIX_PATH
# Homebrew 安装的 VTK 可能是 vtk-9.4 等，且 GUISupportQt 依赖 Qt6（组件名必须全大写 GUISupportQt）
if(NOT VTK_DIR)
  foreach(_vtk_ver 9.4 9.2 9.0 8)
    if(EXISTS "/opt/homebrew/lib/cmake/vtk-${_vtk_ver}/vtk-config.cmake")
      set(VTK_DIR "/opt/homebrew/lib/cmake/vtk-${_vtk_ver}")
      break()
    elseif(EXISTS "/opt/homebrew/opt/vtk/lib/cmake/vtk-${_vtk_ver}/vtk-config.cmake")
      set(VTK_DIR "/opt/homebrew/opt/vtk/lib/cmake/vtk-${_vtk_ver}")
      break()
    elseif(EXISTS "/usr/local/lib/cmake/vtk-${_vtk_ver}/vtk-config.cmake")
      set(VTK_DIR "/usr/local/lib/cmake/vtk-${_vtk_ver}")
      break()
    endif()
  endforeach()
endif()
set(CMAKE_POLICY_DEFAULT_CMP0071 NEW)
find_package(VTK REQUIRED COMPONENTS
  CommonCore
  RenderingCore
  RenderingOpenGL2
  RenderingAnnotation
  GUISupportQt
  RenderingUI
)
if(VTK_VERSION VERSION_GREATER_EQUAL "9.0")
  message(STATUS "使用 VTK ${VTK_VERSION} (QVTKRenderWidget)")
else()
  message(STATUS "使用 VTK ${VTK_VERSION}")
endif()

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
    src/GeometryReader.cpp
    src/FaceListWidget.cpp
    src/BoundaryCondition.cpp
)

set(HEADERS
    include/MainWindow.h
    include/GeometryViewer.h
    include/GeometryReader.h
    include/FaceListWidget.h
    include/BoundaryCondition.h
)

# ========== 5. 创建可执行文件 ==========
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# ========== 6. 设置包含目录 ==========
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OCC_INCLUDE_DIR}
)

# 链接 Qt6 与 VTK（3D 显示由 VTK 负责）
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${VTK_LIBRARIES}
)
target_include_directories(${PROJECT_NAME} PRIVATE ${VTK_INCLUDE_DIRS})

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
message(STATUS "  - VTK: ${VTK_VERSION}")
