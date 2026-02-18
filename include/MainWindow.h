#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QToolBar>
#include <QSplitter>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QSlider>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStatusBar>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QTextStream>
#include <fstream>
#include "GeometryViewer.h"
#include "GeometryReader.h"
#include "FaceListWidget.h"
#include "BoundaryCondition.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
    
    void loadAndDisplayGeometry(const QString& filePath);

private slots:
    void openFile();
    void toggleLabels();
    void updateFontSize(int size);
    void updateModelScale(int scale);
    void changeDisplayMode(const QString& mode);
    void changeColorTheme(const QString& theme);
    void setView(const QString& viewType);
    void onFaceSelected(int faceIndex);
    void applyBoundaryCondition();
    void exportConfig();
    void updateModelInfo();

private:
    void setupUI();
    QToolBar* createToolbar();
    void updateFileInfo(const QString& filePath);
    void exportJSON(const QString& filePath);
    void exportPython(const QString& filePath);
    void exportText(const QString& filePath);
    
    // UI组件
    QSplitter* m_splitter;
    GeometryViewer* m_viewer;
    FaceListWidget* m_faceListWidget;
    QLabel* m_fileInfoLabel;
    QLabel* m_modelInfoLabel;
    QComboBox* m_displayModeCombo;
    QComboBox* m_colorThemeCombo;
    QComboBox* m_bcTypeCombo;
    QLineEdit* m_bcValueX;
    QLineEdit* m_bcValueY;
    QLineEdit* m_bcValueZ;
    QPushButton* m_toggleLabelsBtn;
    QSlider* m_fontSizeSlider;
    QSlider* m_scaleSlider;
    QStatusBar* m_statusBar;
    
    // 数据
    GeometryReader m_reader;
    std::vector<FaceData> m_faces;
    std::map<int, BoundaryCondition> m_boundaryConditions;
    QString m_currentFile;
    bool m_labelsVisible;
    int m_currentFontSize;
    double m_modelScale;
};

#endif // MAINWINDOW_H
