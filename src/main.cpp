#include "MainWindow.h"
#include <QApplication>
#include <QStyleFactory>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

int main(int argc, char* argv[]) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QApplication app(argc, argv);
    
    // 设置应用程序信息
    app.setApplicationName("几何模型查看器");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("Solid Mechanics Lab");
    
    // 设置样式
    app.setStyle(QStyleFactory::create("Fusion"));
    
    // 创建主窗口
    MainWindow window;
    window.show();
    
    // 如果命令行参数提供了文件路径，自动加载
    if (argc > 1) {
        QString filePath = QString::fromLocal8Bit(argv[1]);
        window.loadAndDisplayGeometry(filePath);
    }
    
    return app.exec();
}
