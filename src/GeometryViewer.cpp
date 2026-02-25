#include "GeometryViewer.h"
#include "GeometryOpenGLWidget.h"
#include "GeometryReader.h"
#include "BoundaryCondition.h"

#include <QVBoxLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QOpenGLWidget>
#include <QtMath>
#include <cmath>
#include <cstdlib>

namespace {

const double AXES_SCALE_FACTOR = 0.2;

double rand01() {
    return static_cast<double>(std::rand()) / RAND_MAX;
}

class LabelOverlay : public QWidget {
public:
    explicit LabelOverlay(GeometryViewer* viewer, QWidget* parent = nullptr)
        : QWidget(parent), m_viewer(viewer) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_TranslucentBackground);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        if (!m_viewer || !m_viewer->labelsVisible()) return;
        GeometryOpenGLWidget* gl = m_viewer->openGLWidget();
        if (!gl) return;
        QMatrix4x4 view = gl->getViewMatrix();
        QMatrix4x4 proj = gl->getProjectionMatrix();
        QMatrix4x4 model;
        model.setToIdentity();
        QMatrix4x4 mvp = proj * view * model;
        QSize vp = gl->getViewportSize();
        if (vp.width() < 1 || vp.height() < 1) return;
        std::vector<QVector3D> centers = gl->getFaceCenters();
        if (centers.empty()) return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::white);
        p.setBrush(Qt::NoBrush);
        QFont font = p.font();
        font.setPixelSize(m_viewer->labelFontSize());
        p.setFont(font);

        for (size_t i = 0; i < centers.size(); ++i) {
            QVector4D world(centers[i], 1.0f);
            QVector4D clip = mvp * world;
            if (qAbs(clip.w()) < 1e-6f) continue;
            float x_ndc = clip.x() / clip.w();
            float y_ndc = clip.y() / clip.w();
            if (x_ndc < -1.5f || x_ndc > 1.5f || y_ndc < -1.5f || y_ndc > 1.5f) continue;
            int sx = static_cast<int>((x_ndc + 1.0f) * 0.5f * vp.width());
            int sy = static_cast<int>((1.0f - y_ndc) * 0.5f * vp.height());
            p.drawText(sx - 10, sy - 5, 20, 20, Qt::AlignCenter, QString::number(static_cast<int>(i) + 1));
        }
    }
private:
    GeometryViewer* m_viewer;
};

} // namespace

GeometryViewer::GeometryViewer(QWidget* parent)
    : QWidget(parent)
    , m_layout(nullptr)
    , m_glWidget(nullptr)
    , m_labelOverlay(nullptr)
    , m_displayMode(Solid)
    , m_colorTheme(Random)
    , m_labelsVisible(true)
    , m_fontSize(14)
    , m_modelScale(1.0)
    , m_highlightedFaceIndex(-1)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);

    m_glWidget = new GeometryOpenGLWidget(this);
    m_layout->addWidget(m_glWidget);

    m_labelOverlay = new LabelOverlay(this, this);
    m_labelOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_labelOverlay->show();
    m_labelOverlay->raise();
    connect(m_glWidget, &QOpenGLWidget::frameSwapped, m_labelOverlay, [this]() { m_labelOverlay->update(); });
}

GeometryViewer::~GeometryViewer() {
    clear();
}

void GeometryViewer::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (m_glWidget && m_labelOverlay) {
        m_labelOverlay->setGeometry(m_glWidget->geometry());
        m_labelOverlay->raise();
    }
}

void GeometryViewer::buildMeshData(std::vector<float>& vertexData, std::vector<QVector3D>& faceCenters) const {
    vertexData.clear();
    faceCenters.clear();
    for (size_t fi = 0; fi < m_faces.size(); ++fi) {
        const FaceData& face = m_faces[fi];
        const std::vector<float>& v = face.mesh.vertices;
        const std::vector<unsigned int>& idx = face.mesh.indices;
        if (v.size() < 9 || idx.size() < 3) continue;

        faceCenters.push_back(QVector3D(static_cast<float>(face.center.X()), static_cast<float>(face.center.Y()), static_cast<float>(face.center.Z())));

        float r, g, b;
        faceColor(fi, r, g, b);

        for (size_t ti = 0; ti + 2 < idx.size(); ti += 3) {
            unsigned int i0 = idx[ti], i1 = idx[ti + 1], i2 = idx[ti + 2];
            if (i0 * 3 + 2 >= v.size() || i1 * 3 + 2 >= v.size() || i2 * 3 + 2 >= v.size()) continue;
            float x0 = v[i0 * 3], y0 = v[i0 * 3 + 1], z0 = v[i0 * 3 + 2];
            float x1 = v[i1 * 3], y1 = v[i1 * 3 + 1], z1 = v[i1 * 3 + 2];
            float x2 = v[i2 * 3], y2 = v[i2 * 3 + 1], z2 = v[i2 * 3 + 2];
            float nx = (y1 - y0) * (z2 - z0) - (z1 - z0) * (y2 - y0);
            float ny = (z1 - z0) * (x2 - x0) - (x1 - x0) * (z2 - z0);
            float nz = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
            float len = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (len < 1e-10f) len = 1.0f;
            nx /= len; ny /= len; nz /= len;
            vertexData.insert(vertexData.end(), { x0, y0, z0, nx, ny, nz, r, g, b });
            vertexData.insert(vertexData.end(), { x1, y1, z1, nx, ny, nz, r, g, b });
            vertexData.insert(vertexData.end(), { x2, y2, z2, nx, ny, nz, r, g, b });
        }
    }
}

void GeometryViewer::faceColor(size_t faceIndex, float& r, float& g, float& b) const {
    bool isHighlight = (static_cast<int>(faceIndex) == m_highlightedFaceIndex);
    if (isHighlight) {
        r = 1.0f; g = 0.8f; b = 0.0f;
        return;
    }
    switch (m_colorTheme) {
        case Uniform:
            r = 0.6f; g = 0.7f; b = 0.9f;
            return;
        case ByBoundaryCondition: {
            int fid = m_faces[faceIndex].index;
            auto it = m_boundaryConditions.find(fid);
            if (it != m_boundaryConditions.end()) {
                double v0 = it->second.values[0], v1 = it->second.values[1], v2 = it->second.values[2];
                r = static_cast<float>(std::max(0., std::min(1., 0.5 + 0.5 * v0 / (1.0 + std::abs(v0)))));
                g = static_cast<float>(std::max(0., std::min(1., 0.5 + 0.5 * v1 / (1.0 + std::abs(v1)))));
                b = static_cast<float>(std::max(0., std::min(1., 0.5 + 0.5 * v2 / (1.0 + std::abs(v2)))));
            } else {
                r = 0.5f; g = 0.5f; b = 0.55f;
            }
            return;
        }
        default:
            if (faceIndex < m_randomColors.size()) {
                r = static_cast<float>(m_randomColors[faceIndex][0]);
                g = static_cast<float>(m_randomColors[faceIndex][1]);
                b = static_cast<float>(m_randomColors[faceIndex][2]);
            } else {
                r = 0.5f; g = 0.6f; b = 0.7f;
            }
            return;
    }
}

double GeometryViewer::modelBoundsLength() const {
    if (m_faces.empty()) return 0.0;
    double b[6] = { 1e30, -1e30, 1e30, -1e30, 1e30, -1e30 };
    for (const auto& face : m_faces) {
        for (size_t i = 0; i + 2 < face.mesh.vertices.size(); i += 3) {
            double x = face.mesh.vertices[i], y = face.mesh.vertices[i+1], z = face.mesh.vertices[i+2];
            if (x < b[0]) b[0] = x; if (x > b[1]) b[1] = x;
            if (y < b[2]) b[2] = y; if (y > b[3]) b[3] = y;
            if (z < b[4]) b[4] = z; if (z > b[5]) b[5] = z;
        }
    }
    double dx = b[1] - b[0], dy = b[3] - b[2], dz = b[5] - b[4];
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

void GeometryViewer::loadGeometry(const std::vector<FaceData>& faces) {
    clear();
    m_faces = faces;
    m_randomColors.resize(faces.size());
    for (size_t i = 0; i < faces.size(); ++i) {
        m_randomColors[i] = {{ 0.3 + 0.6 * rand01(), 0.3 + 0.6 * rand01(), 0.4 + 0.5 * rand01() }};
    }
    std::vector<float> vertexData;
    std::vector<QVector3D> faceCenters;
    buildMeshData(vertexData, faceCenters);
    double L = modelBoundsLength();
    if (L < 1e-10) L = 1.0;
    float axisLen = static_cast<float>(L * AXES_SCALE_FACTOR * m_modelScale);
    m_glWidget->setMeshData(vertexData, faceCenters, axisLen);
    if (m_labelOverlay) m_labelOverlay->update();
}

void GeometryViewer::clear() {
    m_faces.clear();
    m_boundaryConditions.clear();
    m_randomColors.clear();
    m_highlightedFaceIndex = -1;
    m_glWidget->clearMesh();
    if (m_labelOverlay) m_labelOverlay->update();
}

void GeometryViewer::setDisplayMode(DisplayMode mode) {
    m_displayMode = mode;
    m_glWidget->setDisplayMode(static_cast<GeometryOpenGLWidget::DisplayMode>(mode));
}

void GeometryViewer::setColorTheme(ColorTheme theme) {
    m_colorTheme = theme;
    std::vector<float> vertexData;
    std::vector<QVector3D> faceCenters;
    buildMeshData(vertexData, faceCenters);
    m_glWidget->setMeshData(vertexData, faceCenters);
}

void GeometryViewer::setLabelsVisible(bool visible) {
    m_labelsVisible = visible;
    if (m_labelOverlay) m_labelOverlay->update();
}

void GeometryViewer::setFontSize(int size) {
    m_fontSize = size;
    if (m_labelOverlay) m_labelOverlay->update();
}

void GeometryViewer::setModelScale(double scale) {
    m_modelScale = scale;
    if (m_faces.empty()) return;
    std::vector<float> vertexData;
    std::vector<QVector3D> faceCenters;
    buildMeshData(vertexData, faceCenters);
    double L = modelBoundsLength();
    if (L < 1e-10) L = 1.0;
    float axisLen = static_cast<float>(L * AXES_SCALE_FACTOR * m_modelScale);
    m_glWidget->setMeshData(vertexData, faceCenters, axisLen);
}

void GeometryViewer::highlightFace(int faceIndex) {
    m_highlightedFaceIndex = faceIndex;
    std::vector<float> vertexData;
    std::vector<QVector3D> faceCenters;
    buildMeshData(vertexData, faceCenters);
    m_glWidget->setMeshData(vertexData, faceCenters);
}

void GeometryViewer::clearHighlight() {
    m_highlightedFaceIndex = -1;
    std::vector<float> vertexData;
    std::vector<QVector3D> faceCenters;
    buildMeshData(vertexData, faceCenters);
    m_glWidget->setMeshData(vertexData, faceCenters);
}

void GeometryViewer::setBoundaryCondition(int faceIndex, const BoundaryCondition& bc) {
    m_boundaryConditions[faceIndex] = bc;
    if (m_colorTheme == ByBoundaryCondition) {
        std::vector<float> vertexData;
        std::vector<QVector3D> faceCenters;
        buildMeshData(vertexData, faceCenters);
        m_glWidget->setMeshData(vertexData, faceCenters);
    }
}

void GeometryViewer::clearBoundaryCondition(int faceIndex) {
    m_boundaryConditions.erase(faceIndex);
    if (m_colorTheme == ByBoundaryCondition) {
        std::vector<float> vertexData;
        std::vector<QVector3D> faceCenters;
        buildMeshData(vertexData, faceCenters);
        m_glWidget->setMeshData(vertexData, faceCenters);
    }
}

void GeometryViewer::setViewX() { m_glWidget->setViewX(); }
void GeometryViewer::setViewY() { m_glWidget->setViewY(); }
void GeometryViewer::setViewZ() { m_glWidget->setViewZ(); }
void GeometryViewer::setViewIsometric() { m_glWidget->setViewIsometric(); }
void GeometryViewer::resetCamera() { m_glWidget->resetCamera(); }
