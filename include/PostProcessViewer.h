#ifndef POSTPROCESSVIEWER_H
#define POSTPROCESSVIEWER_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QMouseEvent>
#include <QWheelEvent>
#include "PostProcessMesh.h"
#include "PostProcessCamera.h"

class PostProcessViewer : public QOpenGLWidget, private QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    enum DisplayMode { Solid, Wireframe, Points };

    explicit PostProcessViewer(QWidget* parent = nullptr);
    ~PostProcessViewer() override;

    void loadMesh(const PostProcessMesh& mesh);
    void clearMesh();
    void setDisplayMode(DisplayMode mode);

    void setViewX();
    void setViewY();
    void setViewZ();
    void setViewIsometric();
    void resetCamera();

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    bool loadShaders();

    bool m_glInitialized = false;
    DisplayMode m_displayMode = Solid;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer m_vbo;
    int m_vertexCount = 0;
    QOpenGLShaderProgram m_program;
    PostProcessCamera m_camera;
    QPoint m_lastPos;
};

#endif // POSTPROCESSVIEWER_H
