#include "GeometryOpenGLWidget.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSurfaceFormat>
#include <QtMath>

GeometryOpenGLWidget::GeometryOpenGLWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    setFormat(fmt);
    setMinimumSize(100, 100);
}

GeometryOpenGLWidget::~GeometryOpenGLWidget() {
    makeCurrent();
    m_vao.destroy();
    m_vbo.destroy();
    m_axesVao.destroy();
    m_axesVbo.destroy();
    doneCurrent();
}

void GeometryOpenGLWidget::initializeGL() {
    if (!initializeOpenGLFunctions()) {
        qWarning("GeometryOpenGLWidget: initializeOpenGLFunctions failed");
        return;
    }
    glEnable(GL_DEPTH_TEST);

    m_vao.create();
    m_vbo.create();
    m_axesVao.create();
    m_axesVbo.create();

    if (!loadShaders()) {
        return;
    }
    m_glInitialized = true;
}

bool GeometryOpenGLWidget::loadShaders() {
    QString basePath;
    QDir appDir(QCoreApplication::applicationDirPath());
    if (appDir.exists("shaders")) {
        basePath = appDir.absoluteFilePath("shaders");
    } else if (appDir.cdUp() && appDir.exists("shaders")) {
        basePath = appDir.absoluteFilePath("shaders");
    } else {
        basePath = appDir.absoluteFilePath("../resources/shaders");
    }
    QString vertPath = basePath + "/geometry.vert";
    QString fragPath = basePath + "/geometry.frag";

    if (!QFile::exists(vertPath)) vertPath = ":/shaders/geometry.vert";
    if (!QFile::exists(fragPath)) fragPath = ":/shaders/geometry.frag";

    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertPath)) {
        qWarning("GeometryOpenGLWidget: vertex shader: %s", qPrintable(m_program.log()));
        return false;
    }
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragPath)) {
        qWarning("GeometryOpenGLWidget: fragment shader: %s", qPrintable(m_program.log()));
        return false;
    }
    if (!m_program.link()) {
        qWarning("GeometryOpenGLWidget: link: %s", qPrintable(m_program.log()));
        return false;
    }
    return true;
}

void GeometryOpenGLWidget::setMeshData(const std::vector<float>& vertexData, const std::vector<QVector3D>& faceCenters, float axisLength) {
    m_faceCenters = faceCenters;
    m_axisLength = axisLength;
    updateAxesBuffer();
    if (vertexData.empty()) {
        m_vertexCount = 0;
        update();
        return;
    }
    makeCurrent();
    if (!m_glInitialized || !m_vao.isCreated() || !m_vbo.isCreated()) {
        doneCurrent();
        m_vertexCount = 0;
        update();
        return;
    }
    m_vertexCount = static_cast<int>(vertexData.size()) / 9;  // 9 floats per vertex
    m_vbo.bind();
    m_vbo.allocate(vertexData.data(), static_cast<int>(vertexData.size() * sizeof(float)));
    m_vbo.release();
    doneCurrent();
    update();
}

void GeometryOpenGLWidget::clearMesh() {
    m_vertexCount = 0;
    m_faceCenters.clear();
    m_axisLength = 0.0f;
    updateAxesBuffer();
    if (m_glInitialized && m_vbo.isCreated()) {
        makeCurrent();
        m_vbo.bind();
        m_vbo.allocate(nullptr, 0);
        m_vbo.release();
        doneCurrent();
    }
    update();
}

void GeometryOpenGLWidget::updateAxesBuffer() {
    if (m_axisLength <= 0.0f || !m_glInitialized || !m_axesVbo.isCreated()) return;
    makeCurrent();
    float L = m_axisLength;
    // 6 vertices: origin->X (red), origin->Y (green), origin->Z (blue); each vertex pos(3)+normal(3)+color(3)
    std::vector<float> axes = {
        0, 0, 0, 0, 0, 0, 1, 0, 0,
        L, 0, 0, 0, 0, 0, 1, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1, 0,
        0, L, 0, 0, 0, 0, 0, 1, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 1,
        0, 0, L, 0, 0, 0, 0, 0, 1
    };
    m_axesVbo.bind();
    m_axesVbo.allocate(axes.data(), static_cast<int>(axes.size() * sizeof(float)));
    m_axesVbo.release();
    doneCurrent();
}

void GeometryOpenGLWidget::setDisplayMode(DisplayMode mode) {
    m_displayMode = mode;
    update();
}

void GeometryOpenGLWidget::setViewX() {
    m_camera.setViewX();
    update();
}

void GeometryOpenGLWidget::setViewY() {
    m_camera.setViewY();
    update();
}

void GeometryOpenGLWidget::setViewZ() {
    m_camera.setViewZ();
    update();
}

void GeometryOpenGLWidget::setViewIsometric() {
    m_camera.setViewIsometric();
    update();
}

void GeometryOpenGLWidget::resetCamera() {
    m_camera.resetCamera();
    update();
}

QMatrix4x4 GeometryOpenGLWidget::getViewMatrix() const {
    return m_camera.view;
}

QMatrix4x4 GeometryOpenGLWidget::getProjectionMatrix() const {
    return m_camera.projection;
}

void GeometryOpenGLWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_camera.setAspect(w, h);
}

void GeometryOpenGLWidget::paintGL() {
    glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_glInitialized || !m_vao.isCreated() || !m_vbo.isCreated()) {
        return;
    }
    if (!m_program.isLinked() || m_vertexCount <= 0) {
        return;
    }

    m_vao.bind();
    m_vbo.bind();
    m_program.bind();

    m_program.setUniformValue("model", m_model);
    m_program.setUniformValue("view", m_camera.view);
    m_program.setUniformValue("projection", m_camera.projection);
    QVector3D lightDir(2, 3, 4);
    lightDir.normalize();
    m_program.setUniformValue("lightDir", lightDir);

    m_program.setAttributeBuffer("position", GL_FLOAT, 0, 3, 9 * sizeof(float));
    m_program.setAttributeBuffer("normal", GL_FLOAT, 3 * sizeof(float), 3, 9 * sizeof(float));
    m_program.setAttributeBuffer("color", GL_FLOAT, 6 * sizeof(float), 3, 9 * sizeof(float));
    m_program.enableAttributeArray("position");
    m_program.enableAttributeArray("normal");
    m_program.enableAttributeArray("color");

    if (m_displayMode == Solid) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    } else if (m_displayMode == Wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    } else {
        glPointSize(3.0f);
        glDrawArrays(GL_POINTS, 0, m_vertexCount);
    }

    m_program.release();
    m_vbo.release();
    m_vao.release();

    // Axes
    if (m_axisLength > 0.0f && m_axesVao.isCreated() && m_axesVbo.isCreated()) {
        m_axesVao.bind();
        m_axesVbo.bind();
        m_program.bind();
        m_program.setUniformValue("model", m_model);
        m_program.setUniformValue("view", m_camera.view);
        m_program.setUniformValue("projection", m_camera.projection);
        m_program.setUniformValue("lightDir", QVector3D(0, 0, 1));
        m_program.setAttributeBuffer("position", GL_FLOAT, 0, 3, 9 * sizeof(float));
        m_program.setAttributeBuffer("normal", GL_FLOAT, 3 * sizeof(float), 3, 9 * sizeof(float));
        m_program.setAttributeBuffer("color", GL_FLOAT, 6 * sizeof(float), 3, 9 * sizeof(float));
        m_program.enableAttributeArray("position");
        m_program.enableAttributeArray("normal");
        m_program.enableAttributeArray("color");
        glDrawArrays(GL_LINES, 0, 6);
        m_program.release();
        m_axesVbo.release();
        m_axesVao.release();
    }
}

void GeometryOpenGLWidget::mousePressEvent(QMouseEvent* event) {
    m_lastPos = event->pos();
}

void GeometryOpenGLWidget::mouseMoveEvent(QMouseEvent* event) {
    QPointF delta = event->pos() - m_lastPos;
    m_lastPos = event->pos();
    int w = width(), h = height();
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    m_camera.mouseMove(static_cast<float>(delta.x()) / w, static_cast<float>(delta.y()) / h);
    update();
}

void GeometryOpenGLWidget::wheelEvent(QWheelEvent* event) {
    float delta = 0.0f;
    QPoint px = event->pixelDelta();
    if (px.y() != 0) {
        delta = px.y() * 0.015f;
    } else {
        delta = event->angleDelta().y() / 120.0f;
        if (qAbs(delta) < 0.5f && delta != 0.0f)
            delta = (delta > 0 ? 0.5f : -0.5f);
    }
    m_camera.mouseWheel(delta);
    update();
    event->accept();
}
