#ifndef GEOMETRYOPENGLWIDGET_H
#define GEOMETRYOPENGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QVector3D>
#include <QPoint>
#include <QMouseEvent>
#include <QWheelEvent>
#include "PostProcessCamera.h"
#include <vector>
#include <array>

class GeometryOpenGLWidget : public QOpenGLWidget, private QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    enum DisplayMode { Solid, Wireframe, Points };

    explicit GeometryOpenGLWidget(QWidget* parent = nullptr);
    ~GeometryOpenGLWidget() override;

    // Mesh: vertices with position(3) + normal(3) + color(3) per vertex; faceCenters for labels; axisLength for axes (0 = hide)
    void setMeshData(const std::vector<float>& vertexData, const std::vector<QVector3D>& faceCenters, float axisLength = 0.0f);
    void clearMesh();

    void setDisplayMode(DisplayMode mode);

    void setViewX();
    void setViewY();
    void setViewZ();
    void setViewIsometric();
    void resetCamera();

    // For label overlay: 3D -> 2D projection
    QMatrix4x4 getViewMatrix() const;
    QMatrix4x4 getProjectionMatrix() const;
    QSize getViewportSize() const { return size(); }
    std::vector<QVector3D> getFaceCenters() const { return m_faceCenters; }

signals:
    void faceSelected(int faceIndex);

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

    QMatrix4x4 m_model;
    PostProcessCamera m_camera;
    QPoint m_lastPos;
    std::vector<QVector3D> m_faceCenters;
    float m_axisLength = 0.0f;
    QOpenGLVertexArrayObject m_axesVao;
    QOpenGLBuffer m_axesVbo;
    void updateAxesBuffer();
};

#endif // GEOMETRYOPENGLWIDGET_H
