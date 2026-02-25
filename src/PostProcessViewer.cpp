#include "PostProcessViewer.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSurfaceFormat>

PostProcessViewer::PostProcessViewer(QWidget* parent)
    : QOpenGLWidget(parent)
{
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    setFormat(fmt);
    setMinimumSize(100, 100);
}

PostProcessViewer::~PostProcessViewer() {
    makeCurrent();
    m_vao.destroy();
    m_vbo.destroy();
    doneCurrent();
}

void PostProcessViewer::initializeGL() {
    if (!initializeOpenGLFunctions()) {
        qWarning("PostProcessViewer: initializeOpenGLFunctions failed (e.g. OpenGL 3.3 not available)");
        return;
    }
    glEnable(GL_DEPTH_TEST);

    m_vao.create();
    m_vbo.create();

    if (!loadShaders()) {
        return;
    }
    m_glInitialized = true;
}

bool PostProcessViewer::loadShaders() {
    QString basePath;
    QDir appDir(QCoreApplication::applicationDirPath());
    if (appDir.exists("shaders")) {
        basePath = appDir.absoluteFilePath("shaders");
    } else if (appDir.cdUp() && appDir.exists("shaders")) {
        basePath = appDir.absoluteFilePath("shaders");
    } else {
        basePath = appDir.absoluteFilePath("../resources/shaders");
    }
    QString vertPath = basePath + "/postprocess.vert";
    QString fragPath = basePath + "/postprocess.frag";

    if (!QFile::exists(vertPath)) vertPath = ":/shaders/postprocess.vert";
    if (!QFile::exists(fragPath)) fragPath = ":/shaders/postprocess.frag";

    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertPath)) {
        qWarning("PostProcessViewer: vertex shader: %s", qPrintable(m_program.log()));
        return false;
    }
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragPath)) {
        qWarning("PostProcessViewer: fragment shader: %s", qPrintable(m_program.log()));
        return false;
    }
    if (!m_program.link()) {
        qWarning("PostProcessViewer: link: %s", qPrintable(m_program.log()));
        return false;
    }
    return true;
}

void PostProcessViewer::loadMesh(const PostProcessMesh& mesh) {
    qDebug() << "[PostProcessViewer] loadMesh: start, mesh.vertices.size() =" << mesh.vertices.size();
    if (mesh.vertices.empty()) {
        qDebug() << "[PostProcessViewer] loadMesh: empty mesh, clearing";
        m_vertexCount = 0;
        update();
        return;
    }
    makeCurrent();
    if (!m_glInitialized || !m_vao.isCreated() || !m_vbo.isCreated()) {
        qWarning("PostProcessViewer: loadMesh skipped - OpenGL not initialized (VAO/VBO not created)");
        doneCurrent();
        m_vertexCount = 0;
        update();
        return;
    }
    m_vertexCount = static_cast<int>(mesh.vertices.size());
    m_vbo.bind();
    m_vbo.allocate(mesh.vertices.data(), static_cast<int>(mesh.vertices.size() * sizeof(PostProcessVertex)));
    m_vbo.release();
    doneCurrent();
    update();
    qDebug() << "[PostProcessViewer] loadMesh: done, m_vertexCount =" << m_vertexCount;
}

void PostProcessViewer::clearMesh() {
    m_vertexCount = 0;
    if (m_glInitialized && m_vbo.isCreated()) {
        makeCurrent();
        m_vbo.bind();
        m_vbo.allocate(nullptr, 0);
        m_vbo.release();
        doneCurrent();
    }
    update();
}

void PostProcessViewer::setDisplayMode(DisplayMode mode) {
    m_displayMode = mode;
    update();
}

void PostProcessViewer::setViewX() {
    m_camera.setViewX();
    update();
}

void PostProcessViewer::setViewY() {
    m_camera.setViewY();
    update();
}

void PostProcessViewer::setViewZ() {
    m_camera.setViewZ();
    update();
}

void PostProcessViewer::setViewIsometric() {
    m_camera.setViewIsometric();
    update();
}

void PostProcessViewer::resetCamera() {
    m_camera.resetCamera();
    update();
}

void PostProcessViewer::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_camera.setAspect(w, h);
}

void PostProcessViewer::paintGL() {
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

    m_program.setUniformValue("model", m_camera.model);
    m_program.setUniformValue("view", m_camera.view);
    m_program.setUniformValue("projection", m_camera.projection);

    QVector3D lightDir(2, 3, 4);
    lightDir.normalize();
    m_program.setUniformValue("lightDir", lightDir);

    m_program.setAttributeBuffer("position", GL_FLOAT,
                                 offsetof(PostProcessVertex, position), 3,
                                 sizeof(PostProcessVertex));
    m_program.setAttributeBuffer("normal", GL_FLOAT,
                                 offsetof(PostProcessVertex, normal), 3,
                                 sizeof(PostProcessVertex));
    m_program.enableAttributeArray("position");
    m_program.enableAttributeArray("normal");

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
}

void PostProcessViewer::mousePressEvent(QMouseEvent* event) {
    m_lastPos = event->pos();
}

void PostProcessViewer::mouseMoveEvent(QMouseEvent* event) {
    QPointF delta = event->pos() - m_lastPos;
    m_lastPos = event->pos();
    int w = width(), h = height();
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    m_camera.mouseMove(static_cast<float>(delta.x()) / w, static_cast<float>(delta.y()) / h);
    update();
}

void PostProcessViewer::wheelEvent(QWheelEvent* event) {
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
