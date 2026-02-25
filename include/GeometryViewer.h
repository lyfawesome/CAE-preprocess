#ifndef GEOMETRYVIEWER_H
#define GEOMETRYVIEWER_H

#include <QWidget>
#include <QString>
#include <QVector3D>
#include <vector>
#include <map>
#include <array>

struct FaceData;
struct BoundaryCondition;

class QVBoxLayout;
#include "GeometryOpenGLWidget.h"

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

    GeometryOpenGLWidget* openGLWidget() const { return m_glWidget; }
    bool labelsVisible() const { return m_labelsVisible; }
    int labelFontSize() const { return m_fontSize; }

signals:
    void faceSelected(int faceIndex);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void buildMeshData(std::vector<float>& vertexData, std::vector<QVector3D>& faceCenters) const;
    void faceColor(size_t faceIndex, float& r, float& g, float& b) const;
    double modelBoundsLength() const;

    QVBoxLayout* m_layout;
    GeometryOpenGLWidget* m_glWidget;
    QWidget* m_labelOverlay;

    std::vector<FaceData> m_faces;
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
