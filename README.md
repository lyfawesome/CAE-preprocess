# BREP/STEP几何模型查看器

一个基于C++、Qt和OpenGL的几何模型查看器，支持BREP和STEP格式文件的读取、可视化和边界条件管理。

## 功能特性

- **文件格式支持**: 支持BREP和STEP格式的几何文件
- **3D可视化**: 使用OpenGL进行高性能3D渲染
- **面管理**: 显示、搜索、选择模型中的所有面
- **边界条件**: 为面设置边界条件（固定位移、施加力、施加压力、对称约束）
- **导出功能**: 将边界条件配置导出为JSON、Python脚本或文本格式
- **视图控制**: 支持多种视图模式（实体、线框、点）和视图方向（X/Y/Z/等轴）
- **颜色主题**: 支持随机、统一、按边界条件着色
- **后处理**: 支持打开后处理网格文件（当前支持 OBJ），使用 OpenGL 独立渲染；界面为前处理/后处理双 Tab，后续可扩展 VTK 等格式（通过 `IMeshReader` 与 `MeshReaderRegistry`）

## 依赖要求

### macOS (使用Homebrew)

```bash
# 安装Qt5（项目强制使用Qt5以避免AGL框架问题）
brew install qt@5

# 安装OpenCASCADE
brew install opencascade

# 安装CMake (如果还没有)
brew install cmake
```

### Linux (Ubuntu/Debian)

```bash
sudo apt-get update
sudo apt-get install qt5-default libqt5opengl5-dev  # 使用Qt5（与macOS保持一致）
sudo apt-get install libopencascade-dev
sudo apt-get install cmake build-essential
```

## 构建项目

```bash
# 创建构建目录
mkdir build
cd build

# 配置CMake
cmake ..

# 编译
make

# 运行
./bin/BREPViewer
```

## 使用方法

1. **打开文件**: 点击工具栏上的"📂 打开文件"按钮，选择BREP或STEP文件
2. **查看模型**: 模型会自动加载并显示在3D视图中
3. **选择面**: 在左侧面板的面列表中选择一个或多个面
4. **设置边界条件**: 
   - 选择边界条件类型（固定位移、施加力、施加压力、对称约束）
   - 输入XYZ方向的值
   - 点击"应用到选中面"
5. **导出配置**: 点击工具栏上的"💾 导出"按钮，选择导出格式

## 视图控制

- **鼠标左键拖拽**: 旋转视图
- **鼠标滚轮**: 缩放视图
- **工具栏按钮**: X/Y/Z/等轴视图、重置相机
- **显示模式**: 实体/线框/点模式切换
- **颜色主题**: 随机/统一/按边界条件

## 项目结构

```
brep+view/
├── CMakeLists.txt          # CMake构建配置
├── src/                    # 源文件
│   ├── main.cpp           # 程序入口
│   ├── MainWindow.cpp     # 主窗口实现
│   ├── GeometryViewer.cpp # OpenGL渲染实现
│   ├── GeometryReader.cpp # 几何文件读取
│   ├── FaceListWidget.cpp # 面列表组件
│   └── BoundaryCondition.cpp
├── include/                # 头文件
│   ├── MainWindow.h
│   ├── GeometryViewer.h
│   ├── GeometryReader.h
│   ├── FaceListWidget.h
│   └── BoundaryCondition.h
└── README.md              # 本文件
```

## 技术栈

- **C++17**: 编程语言
- **Qt6/Qt5**: GUI框架
- **OpenGL**: 3D渲染
- **OpenCASCADE**: 几何文件读取和处理
- **CMake**: 构建系统

## 注意事项

1. **Qt版本**: 项目强制使用Qt5，以避免Qt6在macOS上的AGL框架问题
   - Qt5在macOS上使用Cocoa/NSOpenGLView，不依赖已弃用的AGL框架
   - 如果系统只安装了Qt6，请先安装Qt5: `brew install qt@5`
2. 确保OpenCASCADE和Qt5已正确安装并配置
3. macOS上OpenCASCADE的默认路径是`/opt/homebrew/opt/opencascade`
4. 如果遇到链接错误，请检查CMakeLists.txt中的库路径
5. 某些复杂的STEP文件可能需要较长的加载时间

## 许可证

本项目仅供学习和研究使用。
