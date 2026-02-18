#ifndef GEOMETRYREADER_H
#define GEOMETRYREADER_H

#include <string>
#include <vector>
#include <memory>

// OpenCASCADE includes
#include <TopoDS_Shape.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Pnt.hxx>

struct TriangleMesh {
    std::vector<float> vertices;  // x, y, z coordinates
    std::vector<unsigned int> indices;  // triangle indices
    gp_Pnt center;  // face center point
};

struct FaceData {
    TopoDS_Face face;
    TriangleMesh mesh;
    gp_Pnt center;
    int index;
};

class GeometryReader {
public:
    GeometryReader();
    ~GeometryReader();

    // 读取BREP文件
    bool readBREPFile(const std::string& filePath);
    
    // 读取STEP文件
    bool readSTEPFile(const std::string& filePath);
    
    // 提取所有面
    std::vector<FaceData> extractFaces();
    
    // 获取形状
    const TopoDS_Shape& getShape() const { return m_shape; }
    
    // 计算边界框
    void getBoundingBox(double& xMin, double& yMin, double& zMin,
                       double& xMax, double& yMax, double& zMax) const;

private:
    TopoDS_Shape m_shape;
    std::vector<TopoDS_Shape> m_shapes;  // 用于存储多个形状（装配体）
    
    // 三角化面
    TriangleMesh triangulateFace(const TopoDS_Face& face);
    
    // 计算面的中心点
    gp_Pnt calculateFaceCenter(const TopoDS_Face& face);
};

#endif // GEOMETRYREADER_H
