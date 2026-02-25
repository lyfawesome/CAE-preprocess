#include "ObjReader.h"
#include <QDebug>
#include <fstream>
#include <QtMath>
#include <sstream>
#include <array>

namespace {

static QVector3D computeNormalBiased(const QVector3D& a, const QVector3D& b, const QVector3D& c) {
    QVector3D ab = b - a;
    QVector3D ac = c - a;
    QVector3D n = QVector3D::crossProduct(ab, ac);
    float nlen = n.length();
    if (nlen != 0) {
        float labc = ab.length() * ac.length();
        if (labc >= nlen) {
            n *= qAsin(nlen / labc) / nlen;
        } else {
            n *= 1.0f / nlen;
        }
    }
    return n;
}

} // namespace

bool ObjReader::read(const QString& path, PostProcessMesh& out) {
    qDebug() << "[ObjReader] read: start, path =" << path;
    std::ifstream file(path.toStdString());
    if (!file.is_open()) {
        qWarning() << "ObjReader: failed to open" << path;
        return false;
    }
    qDebug() << "[ObjReader] read: file opened";

    std::vector<PostProcessVertex> vertices;
    std::vector<std::array<quint32, 3>> faces;

    std::string line;
    while (std::getline(file, line)) {
        if (line.size() >= 2 && line[0] == 'v' && line[1] == ' ') {
            std::istringstream s(line.substr(2));
            QVector3D vertex;
            s >> vertex[0] >> vertex[2] >> vertex[1];
            vertex[1] = -vertex[1];
            vertices.push_back({vertex, {}});
        } else if (line.size() >= 2 && line[0] == 'f' && line[1] == ' ') {
            std::istringstream s(line.substr(2));
            std::string splitted;
            std::vector<quint32> indices;
            while (std::getline(s, splitted, ' ')) {
                if (splitted.empty()) continue;
                quint32 index = 1;
                std::istringstream(splitted) >> index;
                indices.push_back(index - 1);
            }
            for (size_t i = 2; i < indices.size(); i++) {
                faces.push_back({{indices[0], indices[i - 1], indices[i]}});
            }
        }
    }
    file.close();
    qDebug() << "[ObjReader] read: parsed vertices =" << vertices.size() << ", faces =" << faces.size();

    const quint32 nv = static_cast<quint32>(vertices.size());
    for (const auto& face : faces) {
        if (face[0] >= nv || face[1] >= nv || face[2] >= nv) {
            qWarning() << "[ObjReader] read: face index out of range, max vertex index =" << nv
                       << "face =" << face[0] << face[1] << face[2];
            continue;
        }
        auto& a = vertices[face[0]];
        auto& b = vertices[face[1]];
        auto& c = vertices[face[2]];
        QVector3D n = computeNormalBiased(a.position, b.position, c.position);
        a.normal += n;
        b.normal += n;
        c.normal += n;
    }
    for (auto& v : vertices) {
        v.normal.normalize();
    }
    qDebug() << "[ObjReader] read: normals computed";

    out.vertices.clear();
    out.vertices.reserve(faces.size() * 3);
    for (const auto& face : faces) {
        if (face[0] >= nv || face[1] >= nv || face[2] >= nv)
            continue;
        out.vertices.push_back(vertices[face[0]]);
        out.vertices.push_back(vertices[face[1]]);
        out.vertices.push_back(vertices[face[2]]);
    }
    qDebug() << "[ObjReader] read: done, out.vertices.size() =" << out.vertices.size();
    return true;
}

QStringList ObjReader::supportedExtensions() const {
    return {"obj"};
}
