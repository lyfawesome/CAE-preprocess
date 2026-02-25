#include "MainWindow.h"
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <cmath>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_labelsVisible(true)
    , m_currentFontSize(14)
    , m_modelScale(1.0)
{
    setWindowTitle("几何模型查看器 - 支持BREP/STEP格式");
    setGeometry(100, 100, 1400, 900);
    
    setupUI();
    
    // 应用样式
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #2b2b2b;
            color: #e0e0e0;
        }
        QGroupBox {
            font-weight: bold;
            border: 1px solid #555;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px 0 5px;
        }
        QPushButton {
            background-color: #4a86e8;
            color: white;
            border: none;
            padding: 8px 16px;
            border-radius: 4px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #3a76d8;
        }
        QPushButton:pressed {
            background-color: #2a66c8;
        }
        QLineEdit, QComboBox, QListWidget {
            background-color: #3c3c3c;
            color: #e0e0e0;
            border: 1px solid #555;
            border-radius: 3px;
            padding: 5px;
        }
        QLabel {
            padding: 4px;
        }
        QSlider::groove:horizontal {
            border: 1px solid #555;
            height: 8px;
            background: #3c3c3c;
            border-radius: 4px;
        }
        QSlider::handle:horizontal {
            background: #4a86e8;
            border: 1px solid #555;
            width: 18px;
            margin: -2px 0;
            border-radius: 9px;
        }
    )");
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUI() {
    // 创建工具栏
    QToolBar* toolbar = createToolbar();
    addToolBar(toolbar);
    
    // 中央：Tab（前处理 / 后处理）
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    m_tabWidget = new QTabWidget(this);

    // 创建分割器（前处理）
    m_splitter = new QSplitter(Qt::Horizontal, this);
    
    // 前处理左侧面板
    QWidget* leftPanel = new QWidget();
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    
    // 文件信息组
    QGroupBox* fileGroup = new QGroupBox("文件信息", this);
    QVBoxLayout* fileLayout = new QVBoxLayout();
    m_fileInfoLabel = new QLabel("未加载文件", this);
    m_fileInfoLabel->setWordWrap(true);
    fileLayout->addWidget(m_fileInfoLabel);
    fileGroup->setLayout(fileLayout);
    leftLayout->addWidget(fileGroup);
    
    // 模型信息组
    QGroupBox* modelGroup = new QGroupBox("模型信息", this);
    QVBoxLayout* modelLayout = new QVBoxLayout();
    m_modelInfoLabel = new QLabel("", this);
    m_modelInfoLabel->setWordWrap(true);
    modelLayout->addWidget(m_modelInfoLabel);
    modelGroup->setLayout(modelLayout);
    leftLayout->addWidget(modelGroup);
    
    // 面列表组
    QGroupBox* facesGroup = new QGroupBox("面列表", this);
    QVBoxLayout* facesLayout = new QVBoxLayout();
    m_faceListWidget = new FaceListWidget(this);
    connect(m_faceListWidget, &FaceListWidget::faceSelected, this, &MainWindow::onFaceSelected);
    facesLayout->addWidget(m_faceListWidget);
    facesGroup->setLayout(facesLayout);
    leftLayout->addWidget(facesGroup);
    
    // 边界条件组
    QGroupBox* bcGroup = new QGroupBox("边界条件", this);
    QVBoxLayout* bcLayout = new QVBoxLayout();
    
    QHBoxLayout* bcTypeLayout = new QHBoxLayout();
    bcTypeLayout->addWidget(new QLabel("类型:", this));
    m_bcTypeCombo = new QComboBox(this);
    m_bcTypeCombo->addItems({"固定位移", "施加力", "施加压力", "对称约束"});
    bcTypeLayout->addWidget(m_bcTypeCombo);
    bcLayout->addLayout(bcTypeLayout);
    
    QHBoxLayout* bcValueLayout = new QHBoxLayout();
    bcValueLayout->addWidget(new QLabel("值:", this));
    m_bcValueX = new QLineEdit("0", this);
    m_bcValueX->setPlaceholderText("X");
    m_bcValueY = new QLineEdit("0", this);
    m_bcValueY->setPlaceholderText("Y");
    m_bcValueZ = new QLineEdit("0", this);
    m_bcValueZ->setPlaceholderText("Z");
    bcValueLayout->addWidget(m_bcValueX);
    bcValueLayout->addWidget(m_bcValueY);
    bcValueLayout->addWidget(m_bcValueZ);
    bcLayout->addLayout(bcValueLayout);
    
    QPushButton* applyBcBtn = new QPushButton("应用到选中面", this);
    connect(applyBcBtn, &QPushButton::clicked, this, &MainWindow::applyBoundaryCondition);
    bcLayout->addWidget(applyBcBtn);
    
    bcGroup->setLayout(bcLayout);
    leftLayout->addWidget(bcGroup);
    
    leftLayout->addStretch();
    
    // 右侧面板
    QWidget* rightPanel = new QWidget();
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    
    m_viewer = new GeometryViewer(this);
    rightLayout->addWidget(m_viewer);
    
    m_statusBar = statusBar();
    m_statusBar->showMessage("就绪");
    
    m_splitter->addWidget(leftPanel);
    m_splitter->addWidget(rightPanel);
    m_splitter->setSizes({300, 1100});

    // 前处理 Tab
    m_tabWidget->addTab(m_splitter, "前处理");

    // 后处理 Tab：左侧结果信息 + 右侧 OpenGL 视图
    QWidget* postTab = new QWidget(this);
    QSplitter* postSplitter = new QSplitter(Qt::Horizontal, postTab);
    QWidget* postLeftPanel = new QWidget(this);
    QVBoxLayout* postLeftLayout = new QVBoxLayout(postLeftPanel);
    QGroupBox* postFileGroup = new QGroupBox("结果文件信息", this);
    QVBoxLayout* postFileLayout = new QVBoxLayout();
    m_postFileInfoLabel = new QLabel("请打开后处理文件 (OBJ 等)", this);
    m_postFileInfoLabel->setWordWrap(true);
    postFileLayout->addWidget(m_postFileInfoLabel);
    postFileGroup->setLayout(postFileLayout);
    postLeftLayout->addWidget(postFileGroup);
    postLeftLayout->addStretch();
    m_postProcessViewer = new PostProcessViewer(this);
    postSplitter->addWidget(postLeftPanel);
    postSplitter->addWidget(m_postProcessViewer);
    postSplitter->setSizes({280, 1120});
    QVBoxLayout* postTabLayout = new QVBoxLayout(postTab);
    postTabLayout->setContentsMargins(0, 0, 0, 0);
    postTabLayout->addWidget(postSplitter);
    m_tabWidget->addTab(postTab, "后处理");

    mainLayout->addWidget(m_tabWidget);
}

QToolBar* MainWindow::createToolbar() {
    QToolBar* toolbar = new QToolBar(this);
    toolbar->setMovable(false);
    
    // 打开文件按钮（前处理）
    QPushButton* openBtn = new QPushButton("📂 打开文件", this);
    connect(openBtn, &QPushButton::clicked, this, &MainWindow::openFile);
    toolbar->addWidget(openBtn);

    // 打开后处理文件按钮
    QPushButton* openPostBtn = new QPushButton("📊 打开后处理文件", this);
    connect(openPostBtn, &QPushButton::clicked, this, &MainWindow::openPostProcessFile);
    toolbar->addWidget(openPostBtn);
    
    // 标签显示切换按钮
    m_toggleLabelsBtn = new QPushButton("🔤 隐藏标签", this);
    connect(m_toggleLabelsBtn, &QPushButton::clicked, this, &MainWindow::toggleLabels);
    toolbar->addWidget(m_toggleLabelsBtn);
    
    // 字体大小控制
    toolbar->addWidget(new QLabel("字体大小:", this));
    m_fontSizeSlider = new QSlider(Qt::Horizontal, this);
    m_fontSizeSlider->setRange(8, 36);
    m_fontSizeSlider->setValue(m_currentFontSize);
    m_fontSizeSlider->setFixedWidth(100);
    connect(m_fontSizeSlider, &QSlider::valueChanged, this, &MainWindow::updateFontSize);
    toolbar->addWidget(m_fontSizeSlider);
    
    // 模型缩放控制
    toolbar->addWidget(new QLabel("模型缩放:", this));
    m_scaleSlider = new QSlider(Qt::Horizontal, this);
    m_scaleSlider->setRange(25, 400);
    m_scaleSlider->setValue(100);
    m_scaleSlider->setFixedWidth(100);
    connect(m_scaleSlider, &QSlider::valueChanged, this, &MainWindow::updateModelScale);
    toolbar->addWidget(m_scaleSlider);
    
    // 显示模式
    toolbar->addWidget(new QLabel("显示模式:", this));
    m_displayModeCombo = new QComboBox(this);
    m_displayModeCombo->addItems({"实体", "线框", "点"});
    connect(m_displayModeCombo, &QComboBox::currentTextChanged, this, &MainWindow::changeDisplayMode);
    toolbar->addWidget(m_displayModeCombo);
    
    // 颜色主题
    toolbar->addWidget(new QLabel("颜色:", this));
    m_colorThemeCombo = new QComboBox(this);
    m_colorThemeCombo->addItems({"随机", "统一", "按边界条件"});
    connect(m_colorThemeCombo, &QComboBox::currentTextChanged, this, &MainWindow::changeColorTheme);
    toolbar->addWidget(m_colorThemeCombo);
    
    toolbar->addSeparator();
    
    // 视图控制按钮
    QStringList viewBtns = {"X", "Y", "Z", "等轴", "重置"};
    for (const QString& btnText : viewBtns) {
        QPushButton* btn = new QPushButton(btnText, this);
        connect(btn, &QPushButton::clicked, [this, btnText]() { setView(btnText); });
        toolbar->addWidget(btn);
    }
    
    toolbar->addSeparator();
    
    // 导出按钮
    QPushButton* exportBtn = new QPushButton("💾 导出", this);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::exportConfig);
    toolbar->addWidget(exportBtn);
    
    return toolbar;
}

void MainWindow::openFile() {
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择几何文件",
        "",
        "所有支持格式 (*.brep *.step *.stp);;BREP文件 (*.brep);;STEP文件 (*.step *.stp)"
    );
    
    if (!filePath.isEmpty()) {
        loadAndDisplayGeometry(filePath);
    }
}

void MainWindow::openPostProcessFile() {
    QString filter = "OBJ (*.obj)";
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择后处理文件",
        "",
        filter
    );
    if (!filePath.isEmpty()) {
        loadAndDisplayPostProcess(filePath);
    }
}

void MainWindow::loadAndDisplayPostProcess(const QString& filePath) {
    PostProcessMesh mesh;
    if (!m_meshReaderRegistry.load(filePath, mesh)) {
        QMessageBox::critical(this, "错误", "无法读取后处理文件: " + filePath);
        return;
    }
    if (mesh.vertices.empty()) {
        QMessageBox::warning(this, "警告", "文件中没有网格数据");
        return;
    }

    // Switch to post-process tab first so PostProcessViewer's OpenGL context is created (initializeGL runs).
    m_tabWidget->setCurrentIndex(1);
    QCoreApplication::processEvents();

    m_postProcessViewer->loadMesh(mesh);
    m_currentPostFile = filePath;
    QFileInfo info(filePath);
    int triCount = static_cast<int>(mesh.vertices.size()) / 3;
    m_postFileInfoLabel->setText(
        QString("<b>文件:</b> %1<br><b>顶点:</b> %2<br><b>三角形:</b> %3")
            .arg(info.fileName())
            .arg(mesh.vertices.size())
            .arg(triCount)
    );
    m_statusBar->showMessage(QString("已加载后处理: %1 顶点").arg(mesh.vertices.size()));
}

void MainWindow::loadAndDisplayGeometry(const QString& filePath) {
    try {
        m_statusBar->showMessage("正在加载文件...");
        QApplication::processEvents();
        
        QFileInfo fileInfo(filePath);
        QString ext = fileInfo.suffix().toLower();
        
        bool success = false;
        if (ext == "brep") {
            success = m_reader.readBREPFile(filePath.toStdString());
        } else if (ext == "step" || ext == "stp") {
            success = m_reader.readSTEPFile(filePath.toStdString());
        } else {
            QMessageBox::warning(this, "错误", "不支持的文件格式: " + ext);
            return;
        }
        
        if (!success) {
            QMessageBox::critical(this, "错误", "无法读取文件: " + filePath);
            return;
        }
        
        // 提取面
        m_faces = m_reader.extractFaces();
        if (m_faces.empty()) {
            QMessageBox::warning(this, "警告", "文件中没有找到面");
            return;
        }
        
        // 更新UI
        m_faceListWidget->setFaces(m_faces);
        m_viewer->loadGeometry(m_faces);
        m_currentFile = filePath;
        
        updateFileInfo(filePath);
        updateModelInfo();
        
        m_statusBar->showMessage(QString("已加载 %1 个面").arg(m_faces.size()));
        
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "错误", QString("加载文件失败: %1").arg(e.what()));
    }
}

void MainWindow::updateFileInfo(const QString& filePath) {
    QFileInfo fileInfo(filePath);
    qint64 fileSize = fileInfo.size();
    QString ext = fileInfo.suffix().toUpper();
    QDateTime lastModified = fileInfo.lastModified();
    
    QString infoText = QString(
        "<b>文件:</b> %1<br>"
        "<b>格式:</b> %2<br>"
        "<b>大小:</b> %3 字节<br>"
        "<b>路径:</b> %4<br>"
        "<b>最后修改:</b> %5"
    ).arg(fileInfo.fileName())
     .arg(ext)
     .arg(fileSize)
     .arg(filePath)
     .arg(lastModified.toString("yyyy-MM-dd hh:mm:ss"));
    
    m_fileInfoLabel->setText(infoText);
}

void MainWindow::updateModelInfo() {
    if (m_faces.empty()) {
        m_modelInfoLabel->setText("");
        return;
    }
    
    // 计算边界框
    double xMin, yMin, zMin, xMax, yMax, zMax;
    m_reader.getBoundingBox(xMin, yMin, zMin, xMax, yMax, zMax);
    
    double dimX = xMax - xMin;
    double dimY = yMax - yMin;
    double dimZ = zMax - zMin;
    
    QString infoText = QString(
        "<b>面数量:</b> %1<br>"
        "<b>形状数量:</b> %2<br>"
        "<b>尺寸:</b><br>"
        "&nbsp;&nbsp;X: %3 单位<br>"
        "&nbsp;&nbsp;Y: %4 单位<br>"
        "&nbsp;&nbsp;Z: %5 单位<br>"
        "<b>边界:</b><br>"
        "&nbsp;&nbsp;X: [%6, %7]<br>"
        "&nbsp;&nbsp;Y: [%8, %9]<br>"
        "&nbsp;&nbsp;Z: [%10, %11]"
    ).arg(m_faces.size())
     .arg(1)  // TODO: 获取实际形状数量
     .arg(dimX, 0, 'f', 2)
     .arg(dimY, 0, 'f', 2)
     .arg(dimZ, 0, 'f', 2)
     .arg(xMin, 0, 'f', 2)
     .arg(xMax, 0, 'f', 2)
     .arg(yMin, 0, 'f', 2)
     .arg(yMax, 0, 'f', 2)
     .arg(zMin, 0, 'f', 2)
     .arg(zMax, 0, 'f', 2);
    
    m_modelInfoLabel->setText(infoText);
}

void MainWindow::toggleLabels() {
    m_labelsVisible = !m_labelsVisible;
    m_viewer->setLabelsVisible(m_labelsVisible);
    m_toggleLabelsBtn->setText(m_labelsVisible ? "🔤 隐藏标签" : "🔤 显示标签");
}

void MainWindow::updateFontSize(int size) {
    m_currentFontSize = size;
    m_viewer->setFontSize(size);
}

void MainWindow::updateModelScale(int scale) {
    m_modelScale = scale / 100.0;
    m_viewer->setModelScale(m_modelScale);
}

void MainWindow::changeDisplayMode(const QString& mode) {
    if (m_tabWidget->currentIndex() == 1) {
        if (mode == "线框") {
            m_postProcessViewer->setDisplayMode(PostProcessViewer::Wireframe);
        } else if (mode == "点") {
            m_postProcessViewer->setDisplayMode(PostProcessViewer::Points);
        } else {
            m_postProcessViewer->setDisplayMode(PostProcessViewer::Solid);
        }
    } else {
        if (mode == "线框") {
            m_viewer->setDisplayMode(GeometryViewer::Wireframe);
        } else if (mode == "点") {
            m_viewer->setDisplayMode(GeometryViewer::Points);
        } else {
            m_viewer->setDisplayMode(GeometryViewer::Solid);
        }
    }
}

void MainWindow::changeColorTheme(const QString& theme) {
    if (theme == "统一") {
        m_viewer->setColorTheme(GeometryViewer::Uniform);
    } else if (theme == "按边界条件") {
        m_viewer->setColorTheme(GeometryViewer::ByBoundaryCondition);
    } else {
        m_viewer->setColorTheme(GeometryViewer::Random);
    }
}

void MainWindow::setView(const QString& viewType) {
    if (m_tabWidget->currentIndex() == 1) {
        if (viewType == "X") {
            m_postProcessViewer->setViewX();
        } else if (viewType == "Y") {
            m_postProcessViewer->setViewY();
        } else if (viewType == "Z") {
            m_postProcessViewer->setViewZ();
        } else if (viewType == "等轴") {
            m_postProcessViewer->setViewIsometric();
        } else if (viewType == "重置") {
            m_postProcessViewer->resetCamera();
        }
    } else {
        if (viewType == "X") {
            m_viewer->setViewX();
        } else if (viewType == "Y") {
            m_viewer->setViewY();
        } else if (viewType == "Z") {
            m_viewer->setViewZ();
        } else if (viewType == "等轴") {
            m_viewer->setViewIsometric();
        } else if (viewType == "重置") {
            m_viewer->resetCamera();
        }
    }
}

void MainWindow::onFaceSelected(int faceIndex) {
    m_viewer->highlightFace(faceIndex);
}

void MainWindow::applyBoundaryCondition() {
    std::vector<int> selectedFaces = m_faceListWidget->getSelectedFaceIndices();
    if (selectedFaces.empty()) {
        QMessageBox::warning(this, "警告", "请先选择至少一个面");
        return;
    }
    
    bool okX, okY, okZ;
    double x = m_bcValueX->text().toDouble(&okX);
    double y = m_bcValueY->text().toDouble(&okY);
    double z = m_bcValueZ->text().toDouble(&okZ);
    
    if (!okX || !okY || !okZ) {
        QMessageBox::critical(this, "错误", "边界条件值无效");
        return;
    }
    
    BoundaryCondition::Type type = BoundaryCondition::stringToType(m_bcTypeCombo->currentText().toStdString());
    
    for (int faceIndex : selectedFaces) {
        BoundaryCondition bc(type, x, y, z);
        m_boundaryConditions[faceIndex] = bc;
        m_viewer->setBoundaryCondition(faceIndex, bc);
    }
    
    QMessageBox::information(this, "成功", QString("已为 %1 个面应用边界条件").arg(selectedFaces.size()));
    
    // 如果当前颜色主题是按边界条件，需要更新显示
    if (m_colorThemeCombo->currentText() == "按边界条件") {
        m_viewer->setColorTheme(GeometryViewer::ByBoundaryCondition);
    }
}

void MainWindow::exportConfig() {
    if (m_currentFile.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先加载一个几何文件");
        return;
    }
    
    QString defaultPath = QFileInfo(m_currentFile).baseName() + "_config";
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "保存配置",
        defaultPath,
        "JSON文件 (*.json);;Python脚本 (*.py);;文本文件 (*.txt)"
    );
    
    if (filePath.isEmpty()) {
        return;
    }
    
    QString ext = QFileInfo(filePath).suffix().toLower();
    if (ext == "json") {
        exportJSON(filePath);
    } else if (ext == "py") {
        exportPython(filePath);
    } else {
        exportText(filePath);
    }
}

void MainWindow::exportJSON(const QString& filePath) {
    QJsonObject config;
    config["source_file"] = m_currentFile;
    config["model_scale"] = m_modelScale;
    
    QJsonArray facesArray;
    for (const auto& face : m_faces) {
        QJsonObject faceObj;
        faceObj["id"] = face.index;
        QJsonArray centerArray;
        centerArray.append(face.center.X());
        centerArray.append(face.center.Y());
        centerArray.append(face.center.Z());
        faceObj["center"] = centerArray;
        faceObj["has_boundary_condition"] = m_boundaryConditions.count(face.index) > 0;
        facesArray.append(faceObj);
    }
    config["faces"] = facesArray;
    
    QJsonArray bcArray;
    for (const auto& pair : m_boundaryConditions) {
        QJsonObject bcObj;
        bcObj["face_id"] = pair.first;
        bcObj["type"] = QString::fromStdString(pair.second.typeToString());
        QJsonArray valuesArray;
        valuesArray.append(pair.second.values[0]);
        valuesArray.append(pair.second.values[1]);
        valuesArray.append(pair.second.values[2]);
        bcObj["values"] = valuesArray;
        bcObj["unit"] = QString::fromStdString(pair.second.unit);
        bcArray.append(bcObj);
    }
    config["boundary_conditions"] = bcArray;
    
    QJsonDocument doc(config);
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        QMessageBox::information(this, "成功", "配置已保存到:\n" + filePath);
    } else {
        QMessageBox::critical(this, "错误", "保存文件失败:\n" + file.errorString());
    }
}

void MainWindow::exportPython(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "保存文件失败:\n" + file.errorString());
        return;
    }
    
    QTextStream out(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif
    
    out << "# 自动生成的边界条件配置脚本\n";
    out << "# 源文件: " << m_currentFile << "\n";
    out << "# 生成时间: " << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") << "\n\n";
    out << "boundary_conditions = {\n";
    
    for (const auto& pair : m_boundaryConditions) {
        const BoundaryCondition& bc = pair.second;
        out << "    " << pair.first << ": {\n";
        out << "        \"type\": \"" << QString::fromStdString(bc.typeToString()) << "\",\n";
        out << "        \"values\": [" << bc.values[0] << ", " << bc.values[1] << ", " << bc.values[2] << "],\n";
        out << "        \"unit\": \"" << QString::fromStdString(bc.unit) << "\"\n";
        out << "    },\n";
    }
    
    out << "}\n\n";
    out << "# 使用示例\n";
    out << "def apply_boundary_conditions(simulation):\n";
    out << "    \"\"\"将边界条件应用到仿真中\"\"\"\n";
    out << "    for face_id, bc in boundary_conditions.items():\n";
    out << "        if bc[\"type\"] == \"固定位移\":\n";
    out << "            simulation.add_dirichlet(\n";
    out << "                nodes=face_id,\n";
    out << "                values=bc[\"values\"],\n";
    out << "                directions=[\"x\", \"y\", \"z\"]\n";
    out << "            )\n";
    out << "        elif bc[\"type\"] == \"施加力\":\n";
    out << "            simulation.add_force(\n";
    out << "                face=face_id,\n";
    out << "                force_vector=bc[\"values\"]\n";
    out << "            )\n";
    out << "    print(f\"已应用 {len(boundary_conditions)} 个边界条件\")\n";
    
    QMessageBox::information(this, "成功", "Python脚本已保存到:\n" + filePath);
}

void MainWindow::exportText(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "保存文件失败:\n" + file.errorString());
        return;
    }
    
    QTextStream out(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif
    
    out << "几何模型边界条件配置\n";
    out << "====================\n";
    out << "源文件: " << m_currentFile << "\n";
    out << "生成时间: " << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") << "\n";
    out << "面数量: " << m_faces.size() << "\n";
    out << "边界条件数量: " << m_boundaryConditions.size() << "\n\n";
    out << "边界条件详情:\n";
    
    for (const auto& pair : m_boundaryConditions) {
        const BoundaryCondition& bc = pair.second;
        out << "\n面 " << pair.first << ":\n";
        out << "  类型: " << QString::fromStdString(bc.typeToString()) << "\n";
        out << "  值: X=" << bc.values[0] << " " << QString::fromStdString(bc.unit) 
            << ", Y=" << bc.values[1] << " " << QString::fromStdString(bc.unit) 
            << ", Z=" << bc.values[2] << " " << QString::fromStdString(bc.unit) << "\n";
    }
    
    QMessageBox::information(this, "成功", "文本文件已保存到:\n" + filePath);
}
