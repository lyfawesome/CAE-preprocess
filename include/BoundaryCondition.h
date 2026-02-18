#ifndef BOUNDARYCONDITION_H
#define BOUNDARYCONDITION_H

#include <string>
#include <array>

struct BoundaryCondition {
    enum Type {
        FixedDisplacement,  // 固定位移
        AppliedForce,       // 施加力
        AppliedPressure,    // 施加压力
        SymmetryConstraint  // 对称约束
    };

    Type type;
    std::array<double, 3> values;  // X, Y, Z方向的值
    std::string unit = "mm";

    BoundaryCondition() : type(FixedDisplacement), values({0.0, 0.0, 0.0}) {}
    
    BoundaryCondition(Type t, double x, double y, double z) 
        : type(t), values({x, y, z}) {}

    std::string typeToString() const {
        switch (type) {
            case FixedDisplacement: return "固定位移";
            case AppliedForce: return "施加力";
            case AppliedPressure: return "施加压力";
            case SymmetryConstraint: return "对称约束";
            default: return "未知";
        }
    }

    static Type stringToType(const std::string& str) {
        if (str == "固定位移") return FixedDisplacement;
        if (str == "施加力") return AppliedForce;
        if (str == "施加压力") return AppliedPressure;
        if (str == "对称约束") return SymmetryConstraint;
        return FixedDisplacement;
    }
};

#endif // BOUNDARYCONDITION_H
