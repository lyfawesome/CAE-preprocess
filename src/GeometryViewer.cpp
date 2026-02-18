#include "GeometryViewer.h"
#include "GeometryReader.h"
#include "BoundaryCondition.h"

#include <QVTKOpenGLNativeWidget.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkPolyData.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkTriangle.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkCamera.h>
#include <vtkAxesActor.h>
#include <vtkTextActor3D.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkTextProperty.h>
#include <vtkFollower.h>
#include <vtkVectorText.h>
#include <vtkTransform.h>
#include <vtkMath.h>

#include <QVBoxLayout>
#include <QResizeEvent>
#include <cmath>
#include <cstdlib>

namespace {

const double DEFAULT_VIEW_ANGLE = 30.0;
const double AXES_SCALE_FACTOR = 0.2;

double rand01() {
    return static_cast<double>(std::rand()) / RAND_MAX;
}

void setActorColor(vtkActor* actor, double r, double g, double b) {
    if (actor && actor->GetProperty())
        actor->GetProperty()->SetColor(r, g, b);
}

} // namespace

GeometryViewer::GeometryViewer(QWidget* parent)
    : QWidget(parent)
    , m_layout(nullptr)
    , m_vtkWidget(nullptr)
    , m_renderWindow(nullptr)
    , m_renderer(nullptr)
    , m_axesActor(nullptr)
    , m_displayMode(Solid)
    , m_colorTheme(Random)
    , m_labelsVisible(true)
    , m_fontSize(14)
    , m_modelScale(1.0)
    , m_highlightedFaceIndex(-1)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    m_layout->addWidget(m_vtkWidget);

    m_renderWindow = m_vtkWidget->renderWindow();
    m_renderer = vtkRenderer::New();
    m_renderer->SetBackground(0.15, 0.15, 0.18);
    m_renderWindow->AddRenderer(m_renderer);

    m_axesActor = vtkAxesActor::New();
    m_axesActor->SetTotalLength(1.0, 1.0, 1.0);
    m_renderer->AddActor(m_axesActor);

    m_renderer->ResetCamera();
}

GeometryViewer::~GeometryViewer() {
    clear();
    if (m_axesActor) {
        m_renderer->RemoveActor(m_axesActor);
        m_axesActor->Delete();
        m_axesActor = nullptr;
    }
    if (m_renderer) {
        m_renderer->Delete();
        m_renderer = nullptr;
    }
}

void GeometryViewer::loadGeometry(const std::vector<FaceData>& faces) {
    clear();
    m_faces = faces;
    m_faceActors.clear();
    m_labelActors.clear();
    m_randomColors.clear();
    m_faceActors.resize(faces.size(), nullptr);
    m_labelActors.resize(faces.size(), nullptr);
    m_randomColors.resize(faces.size());
    for (size_t i = 0; i < faces.size(); ++i) {
        m_randomColors[i] = {{ 0.3 + 0.6 * rand01(), 0.3 + 0.6 * rand01(), 0.4 + 0.5 * rand01() }};
    }

    for (size_t i = 0; i < faces.size(); ++i) {
        vtkActor* actor = nullptr;
        buildFaceActor(faces[i], actor);
        if (actor) {
            m_faceActors[i] = actor;
            m_renderer->AddActor(actor);
        }

        vtkBillboardTextActor3D* labelActor = vtkBillboardTextActor3D::New();
        labelActor->SetInput(QString::number(faces[i].index).toUtf8().constData());
        const gp_Pnt& c = faces[i].center;
        labelActor->SetPosition(c.X(), c.Y(), c.Z());
        labelActor->GetTextProperty()->SetFontSize(m_fontSize);
        labelActor->GetTextProperty()->SetColor(1.0, 1.0, 1.0);
        labelActor->SetVisibility(m_labelsVisible ? 1 : 0);
        m_renderer->AddViewProp(labelActor);
        m_labelActors[i] = labelActor;
    }

    updateAllActorRepresentation();
    updateAllActorColors();
    updateAxesScale();
    m_renderer->ResetCamera();
    m_renderWindow->Render();
}

void GeometryViewer::buildFaceActor(const FaceData& face, vtkActor*& outActor) {
    const std::vector<float>& v = face.mesh.vertices;
    const std::vector<unsigned int>& idx = face.mesh.indices;
    if (v.size() < 3 || idx.size() < 3) {
        outActor = nullptr;
        return;
    }

    vtkPoints* points = vtkPoints::New();
    for (size_t i = 0; i + 2 < v.size(); i += 3)
        points->InsertNextPoint(static_cast<double>(v[i]), static_cast<double>(v[i+1]), static_cast<double>(v[i+2]));

    vtkCellArray* polys = vtkCellArray::New();
    for (size_t i = 0; i + 2 < idx.size(); i += 3) {
        vtkTriangle* tri = vtkTriangle::New();
        tri->GetPointIds()->SetId(0, static_cast<vtkIdType>(idx[i]));
        tri->GetPointIds()->SetId(1, static_cast<vtkIdType>(idx[i+1]));
        tri->GetPointIds()->SetId(2, static_cast<vtkIdType>(idx[i+2]));
        polys->InsertNextCell(tri);
        tri->Delete();
    }

    vtkPolyData* polyData = vtkPolyData::New();
    polyData->SetPoints(points);
    polyData->SetPolys(polys);
    points->Delete();
    polys->Delete();

    vtkPolyDataMapper* mapper = vtkPolyDataMapper::New();
    mapper->SetInputData(polyData);
    polyData->Delete();

    vtkActor* actor = vtkActor::New();
    actor->SetMapper(mapper);
    mapper->Delete();
    outActor = actor;
}

void GeometryViewer::clear() {
    for (vtkActor* a : m_faceActors) {
        if (a) {
            m_renderer->RemoveActor(a);
            a->Delete();
        }
    }
    m_faceActors.clear();
    for (vtkBillboardTextActor3D* a : m_labelActors) {
        if (a) {
            m_renderer->RemoveViewProp(a);
            a->Delete();
        }
    }
    m_labelActors.clear();
    m_faces.clear();
    m_highlightedFaceIndex = -1;
    if (m_renderWindow)
        m_renderWindow->Render();
}

void GeometryViewer::setDisplayMode(DisplayMode mode) {
    m_displayMode = mode;
    updateAllActorRepresentation();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::updateAllActorRepresentation() {
    for (vtkActor* a : m_faceActors) {
        if (!a || !a->GetProperty()) continue;
        switch (m_displayMode) {
            case Wireframe:
                a->GetProperty()->SetRepresentationToWireframe();
                break;
            case Points:
                a->GetProperty()->SetRepresentationToPoints();
                a->GetProperty()->SetPointSize(3.0);
                break;
            default:
                a->GetProperty()->SetRepresentationToSurface();
                break;
        }
    }
}

void GeometryViewer::setColorTheme(ColorTheme theme) {
    m_colorTheme = theme;
    updateAllActorColors();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::updateAllActorColors() {
    for (size_t i = 0; i < m_faceActors.size(); ++i) {
        vtkActor* a = m_faceActors[i];
        if (!a) continue;
        bool isHighlight = (static_cast<int>(i) == m_highlightedFaceIndex);
        if (isHighlight) {
            setActorColor(a, 1.0, 0.8, 0.0);
            continue;
        }
        switch (m_colorTheme) {
            case Uniform:
                setActorColor(a, 0.6, 0.7, 0.9);
                break;
            case ByBoundaryCondition: {
                auto it = m_boundaryConditions.find(m_faces[i].index);
                if (it != m_boundaryConditions.end()) {
                    double r = 0.5 + 0.5 * (it->second.values[0] / (1.0 + std::abs(it->second.values[0])));
                    double g = 0.5 + 0.5 * (it->second.values[1] / (1.0 + std::abs(it->second.values[1])));
                    double b = 0.5 + 0.5 * (it->second.values[2] / (1.0 + std::abs(it->second.values[2])));
                    setActorColor(a, std::max(0., std::min(1., r)), std::max(0., std::min(1., g)), std::max(0., std::min(1., b)));
                } else {
                    setActorColor(a, 0.5, 0.5, 0.55);
                }
                break;
            }
            default:
                if (i < m_randomColors.size())
                    setActorColor(a, m_randomColors[i][0], m_randomColors[i][1], m_randomColors[i][2]);
                else
                    setActorColor(a, 0.5, 0.6, 0.7);
                break;
        }
    }
}

void GeometryViewer::setLabelsVisible(bool visible) {
    m_labelsVisible = visible;
    updateLabelVisibility();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::setFontSize(int size) {
    m_fontSize = size;
    for (vtkBillboardTextActor3D* la : m_labelActors) {
        if (la && la->GetTextProperty())
            la->GetTextProperty()->SetFontSize(m_fontSize);
    }
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::setModelScale(double scale) {
    m_modelScale = scale;
    updateAxesScale();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::updateLabelVisibility() {
    for (vtkBillboardTextActor3D* a : m_labelActors)
        if (a) a->SetVisibility(m_labelsVisible ? 1 : 0);
}

void GeometryViewer::updateAxesScale() {
    if (!m_axesActor) return;
    double L = modelBoundsLength();
    if (L <= 0.0) L = 1.0;
    double s = L * AXES_SCALE_FACTOR * m_modelScale;
    m_axesActor->SetTotalLength(s, s, s);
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

void GeometryViewer::highlightFace(int faceIndex) {
    int prev = m_highlightedFaceIndex;
    m_highlightedFaceIndex = faceIndex;
    if (prev >= 0 && prev < static_cast<int>(m_faceActors.size()))
        updateAllActorColors();
    if (faceIndex >= 0 && faceIndex < static_cast<int>(m_faceActors.size()))
        updateAllActorColors();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::clearHighlight() {
    m_highlightedFaceIndex = -1;
    updateAllActorColors();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::setBoundaryCondition(int faceIndex, const BoundaryCondition& bc) {
    m_boundaryConditions[faceIndex] = bc;
    if (m_colorTheme == ByBoundaryCondition)
        updateAllActorColors();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::clearBoundaryCondition(int faceIndex) {
    m_boundaryConditions.erase(faceIndex);
    if (m_colorTheme == ByBoundaryCondition)
        updateAllActorColors();
    if (m_renderWindow) m_renderWindow->Render();
}

void GeometryViewer::setViewX() {
    if (!m_renderer || !m_renderer->GetActiveCamera()) return;
    double* pos = m_renderer->GetActiveCamera()->GetPosition();
    double* fp = m_renderer->GetActiveCamera()->GetFocalPoint();
    double dist = std::sqrt(vtkMath::Distance2BetweenPoints(pos, fp));
    if (dist < 1e-10) dist = modelBoundsLength();
    if (dist < 1e-10) dist = 1.0;
    m_renderer->GetActiveCamera()->SetPosition(fp[0] + dist, fp[1], fp[2]);
    m_renderer->GetActiveCamera()->SetViewUp(0, 1, 0);
    m_renderer->ResetCameraClippingRange();
    m_renderWindow->Render();
}

void GeometryViewer::setViewY() {
    if (!m_renderer || !m_renderer->GetActiveCamera()) return;
    double* pos = m_renderer->GetActiveCamera()->GetPosition();
    double* fp = m_renderer->GetActiveCamera()->GetFocalPoint();
    double dist = std::sqrt(vtkMath::Distance2BetweenPoints(pos, fp));
    if (dist < 1e-10) dist = modelBoundsLength();
    if (dist < 1e-10) dist = 1.0;
    m_renderer->GetActiveCamera()->SetPosition(fp[0], fp[1] + dist, fp[2]);
    m_renderer->GetActiveCamera()->SetViewUp(0, 0, -1);
    m_renderer->ResetCameraClippingRange();
    m_renderWindow->Render();
}

void GeometryViewer::setViewZ() {
    if (!m_renderer || !m_renderer->GetActiveCamera()) return;
    double* pos = m_renderer->GetActiveCamera()->GetPosition();
    double* fp = m_renderer->GetActiveCamera()->GetFocalPoint();
    double dist = std::sqrt(vtkMath::Distance2BetweenPoints(pos, fp));
    if (dist < 1e-10) dist = modelBoundsLength();
    if (dist < 1e-10) dist = 1.0;
    m_renderer->GetActiveCamera()->SetPosition(fp[0], fp[1], fp[2] + dist);
    m_renderer->GetActiveCamera()->SetViewUp(0, 1, 0);
    m_renderer->ResetCameraClippingRange();
    m_renderWindow->Render();
}

void GeometryViewer::setViewIsometric() {
    if (!m_renderer || !m_renderer->GetActiveCamera()) return;
    double* fp = m_renderer->GetActiveCamera()->GetFocalPoint();
    double L = modelBoundsLength();
    if (L < 1e-10) L = 1.0;
    double d = L * 1.5;
    double x = fp[0] + d * 0.57735;
    double y = fp[1] + d * 0.57735;
    double z = fp[2] + d * 0.57735;
    m_renderer->GetActiveCamera()->SetPosition(x, y, z);
    m_renderer->GetActiveCamera()->SetViewUp(0, 1, 0);
    m_renderer->ResetCameraClippingRange();
    m_renderWindow->Render();
}

void GeometryViewer::resetCamera() {
    if (m_renderer) {
        m_renderer->ResetCamera();
        updateAxesScale();
    }
    if (m_renderWindow) m_renderWindow->Render();
}
