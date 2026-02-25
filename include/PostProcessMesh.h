#ifndef POSTPROCESSMESH_H
#define POSTPROCESSMESH_H

#include <QVector3D>
#include <vector>

struct PostProcessVertex {
    QVector3D position;
    QVector3D normal;
};

struct PostProcessMesh {
    std::vector<PostProcessVertex> vertices;
};

#endif // POSTPROCESSMESH_H
