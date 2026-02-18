#include "GeometryReader.h"
#include <iostream>
#include <algorithm>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>

// OpenCASCADE includes
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <STEPControl_Reader.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <GProp_GProps.hxx>
#include <BRepGProp.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <Poly_Array1OfTriangle.hxx>

GeometryReader::GeometryReader() {
}

GeometryReader::~GeometryReader() {
}

bool GeometryReader::readBREPFile(const std::string& filePath) {
    TopoDS_Shape shape;
    BRep_Builder builder;
    
    if (!BRepTools::Read(shape, filePath.c_str(), builder)) {
        std::cerr << "错误：无法读取BREP文件: " << filePath << std::endl;
        return false;
    }
    
    if (shape.IsNull()) {
        std::cerr << "错误：读取的BREP形状为空" << std::endl;
        return false;
    }
    
    m_shape = shape;
    m_shapes.clear();
    m_shapes.push_back(shape);
    
    std::cout << "成功读取BREP文件: " << filePath << std::endl;
    return true;
}

bool GeometryReader::readSTEPFile(const std::string& filePath) {
    STEPControl_Reader reader;
    IFSelect_ReturnStatus status = reader.ReadFile(filePath.c_str());
    
    if (status != IFSelect_ReturnStatus::IFSelect_RetDone) {
        std::cerr << "错误：无法读取STEP文件: " << filePath << std::endl;
        return false;
    }
    
    // 转移所有根实体
    int nbr = reader.NbRootsForTransfer();
    reader.TransferRoots();
    
    // 获取所有形状
    m_shapes.clear();
    int nbShapes = reader.NbShapes();
    
    for (int i = 1; i <= nbShapes; ++i) {
        TopoDS_Shape shape = reader.Shape(i);
        if (!shape.IsNull()) {
            m_shapes.push_back(shape);
        }
    }
    
    if (m_shapes.empty()) {
        std::cerr << "错误：STEP文件中没有找到有效形状" << std::endl;
        return false;
    }
    
    // 如果只有一个形状，直接使用；否则创建复合形状
    if (m_shapes.size() == 1) {
        m_shape = m_shapes[0];
    } else {
        // 创建复合形状
        TopoDS_Compound compound;
        BRep_Builder builder;
        builder.MakeCompound(compound);
        for (const auto& s : m_shapes) {
            builder.Add(compound, s);
        }
        m_shape = compound;
    }
    
    std::cout << "成功读取STEP文件: " << filePath << "，包含 " << m_shapes.size() << " 个形状" << std::endl;
    return true;
}

std::vector<FaceData> GeometryReader::extractFaces() {
    std::vector<FaceData> faces;
    
    if (m_shape.IsNull()) {
        return faces;
    }
    
    int faceIndex = 1;
    
    // 遍历所有形状
    for (const auto& shape : m_shapes) {
        if (shape.IsNull()) continue;
        
        // 为形状生成网格
        BRepMesh_IncrementalMesh mesh(shape, 0.1, true);
        mesh.Perform();
        
        // 遍历所有面
        TopExp_Explorer explorer(shape, TopAbs_FACE);
        while (explorer.More()) {
            TopoDS_Face face = TopoDS::Face(explorer.Current());
            
            FaceData faceData;
            faceData.face = face;
            faceData.index = faceIndex;
            faceData.mesh = triangulateFace(face);
            faceData.center = calculateFaceCenter(face);
            
            faces.push_back(faceData);
            faceIndex++;
            
            explorer.Next();
        }
    }
    
    std::cout << "提取了 " << faces.size() << " 个面" << std::endl;
    return faces;
}

TriangleMesh GeometryReader::triangulateFace(const TopoDS_Face& face) {
    TriangleMesh mesh;
    
    // 创建网格
    BRepMesh_IncrementalMesh faceMesh(face, 0.05, true);
    faceMesh.Perform();
    
    // 获取三角化数据
    TopLoc_Location loc;
    Handle(Poly_Triangulation) triangulation = BRep_Tool::Triangulation(face, loc);
    
    if (triangulation.IsNull()) {
        // 如果三角化失败，尝试更精细的网格
        BRepMesh_IncrementalMesh fineMesh(face, 0.01, true, 0.5, true);
        fineMesh.Perform();
        triangulation = BRep_Tool::Triangulation(face, loc);
    }
    
    if (triangulation.IsNull()) {
        return mesh;  // 返回空网格
    }
    
    // 获取节点
    int numNodes = triangulation->NbNodes();
    
    // 转换顶点坐标
    mesh.vertices.reserve(numNodes * 3);
    for (int i = 1; i <= numNodes; ++i) {
        gp_Pnt pnt = triangulation->Node(i);
        if (!loc.IsIdentity()) {
            pnt.Transform(loc.Transformation());
        }
        mesh.vertices.push_back(static_cast<float>(pnt.X()));
        mesh.vertices.push_back(static_cast<float>(pnt.Y()));
        mesh.vertices.push_back(static_cast<float>(pnt.Z()));
    }
    
    // 获取三角形
    int numTriangles = triangulation->NbTriangles();
    
    // 转换索引（注意OpenCASCADE索引从1开始）
    mesh.indices.reserve(numTriangles * 3);
    for (int i = 1; i <= numTriangles; ++i) {
        int n1, n2, n3;
        triangulation->Triangle(i).Get(n1, n2, n3);
        mesh.indices.push_back(static_cast<unsigned int>(n1 - 1));
        mesh.indices.push_back(static_cast<unsigned int>(n2 - 1));
        mesh.indices.push_back(static_cast<unsigned int>(n3 - 1));
    }
    
    return mesh;
}

gp_Pnt GeometryReader::calculateFaceCenter(const TopoDS_Face& face) {
    // 尝试使用几何属性计算中心
    try {
        GProp_GProps props;
        BRepGProp::SurfaceProperties(face, props);
        return props.CentreOfMass();
    } catch (...) {
        // 如果失败，使用参数中心
        BRepAdaptor_Surface adaptor(face, true);
        double u1 = adaptor.FirstUParameter();
        double u2 = adaptor.LastUParameter();
        double v1 = adaptor.FirstVParameter();
        double v2 = adaptor.LastVParameter();
        
        double uCenter = (u1 + u2) / 2.0;
        double vCenter = (v1 + v2) / 2.0;
        
        return adaptor.Surface().Value(uCenter, vCenter);
    }
}

void GeometryReader::getBoundingBox(double& xMin, double& yMin, double& zMin,
                                   double& xMax, double& yMax, double& zMax) const {
    if (m_shape.IsNull()) {
        xMin = yMin = zMin = xMax = yMax = zMax = 0.0;
        return;
    }
    
    Bnd_Box bbox;
    BRepBndLib::Add(m_shape, bbox);
    bbox.Get(xMin, yMin, zMin, xMax, yMax, zMax);
}
