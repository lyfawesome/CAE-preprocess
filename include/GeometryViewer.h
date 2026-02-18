#ifndef GEOMETRYVIEWER_H
#define GEOMETRYVIEWER_H

#include <QWidget>
#include <QString>
#include <vector>
#include <map>
#include <array>

struct FaceData;
struct BoundaryCondition;

class QVBoxLayout;

// VTK 前向声明（QVTKRenderWidget 在 VTK 中为 QVTKOpenGLNativeWidget 的 typedef）
class QVTKOpenGLNativeWidget;
class vtkRenderer;
class vtkRenderWindow;
class vtkActor;
class vtkAxesActor;
class vtkBillboardTextActor3D;

class GeometryViewer : public QWidget {
    Q_OBJECT

public:
    enum DisplayMode { Solid, Wireframe, Points };
    enum ColorTheme { Random, Uniform, ByBoundaryCondition };

    explicit GeometryViewer(QWidget* parent = nullptr);
    ~GeometryViewer();

    void loadGeometry(const std::vector<FaceData>& faces);
    void clear();

    void setDisplayMode(DisplayMode mode);
    void setColorTheme(ColorTheme theme);
    void setLabelsVisible(bool visible);
    void setFontSize(int size);
    void setModelScale(double scale);

    void highlightFace(int faceIndex);
    void clearHighlight();

    void setBoundaryCondition(int faceIndex, const BoundaryCondition& bc);
    void clearBoundaryCondition(int faceIndex);

    void setViewX();
    void setViewY();
    void setViewZ();
    void setViewIsometric();
    void resetCamera();

signals:
    void faceSelected(int faceIndex);

private:
    void buildFaceActor(const FaceData& face, vtkActor*& outActor);
    void updateAllActorRepresentation();
    void updateAllActorColors();
    void updateLabelVisibility();
    void updateAxesScale();
    double modelBoundsLength() const;

    QVBoxLayout* m_layout;
    QVTKOpenGLNativeWidget* m_vtkWidget;
    vtkRenderWindow* m_renderWindow;
    vtkRenderer* m_renderer;
    vtkAxesActor* m_axesActor;

    std::vector<FaceData> m_faces;
    std::vector<vtkActor*> m_faceActors;
    std::vector<vtkBillboardTextActor3D*> m_labelActors;
    std::map<int, BoundaryCondition> m_boundaryConditions;
    std::vector<std::array<double, 3>> m_randomColors;

    DisplayMode m_displayMode;
    ColorTheme m_colorTheme;
    bool m_labelsVisible;
    int m_fontSize;
    double m_modelScale;
    int m_highlightedFaceIndex;
};

#endif // GEOMETRYVIEWER_H
