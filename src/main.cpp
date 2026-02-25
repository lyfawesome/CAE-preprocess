#include "MainWindow.h"
#include <QApplication>
#include <QStyleFactory>
#include <QSurfaceFormat>

int main(int argc, char* argv[]) {
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(fmt);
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
    
    // 命令行参数：若为 .obj 则作为后处理文件加载，否则作为前处理几何文件加载
    if (argc > 1) {
        QString filePath = QString::fromLocal8Bit(argv[1]);
        if (filePath.endsWith(".obj", Qt::CaseInsensitive)) {
            window.loadAndDisplayPostProcess(filePath);
        } else {
            window.loadAndDisplayGeometry(filePath);
        }
    }
    
    return app.exec();
}
