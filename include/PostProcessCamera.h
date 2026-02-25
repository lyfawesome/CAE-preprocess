#ifndef POSTPROCESSCAMERA_H
#define POSTPROCESSCAMERA_H

#include <QMatrix4x4>
#include <QVector3D>
#include <QtMath>

struct PostProcessCamera {
    QMatrix4x4 model;
    QMatrix4x4 view;
    QMatrix4x4 projection;

    float aspect = 1.0f;
    QVector3D target{0, 0, 0};
    float distance = 8.0f;
    float phi = 0.0f;
    float theta = qDegreesToRadians(45.0f);
    float fov = 30.0f;
    QVector3D viewUp{0, 0, 1};

    PostProcessCamera() {
        updateProjection();
        updateView();
    }

    void setViewX();
    void setViewY();
    void setViewZ();
    void setViewIsometric();
    void resetCamera();

    void setAspect(int w, int h) {
        aspect = static_cast<float>(w) / qMax(1, h);
        updateProjection();
    }

    void mouseMove(float dx, float dy) {
        dx *= qTan(qDegreesToRadians(fov) / 2.0f) * 4.0f * aspect;
        dy *= qTan(qDegreesToRadians(fov) / 2.0f) * 4.0f;
        phi += dx;
        if (phi > M_PI * 2) phi -= static_cast<float>(M_PI * 2);
        if (phi < 0) phi += static_cast<float>(M_PI * 2);
        theta += dy;
        theta = qMin(theta, static_cast<float>(M_PI / 2 - 1e-6));
        theta = qMax(theta, static_cast<float>(-M_PI / 2 + 1e-6));
        updateView();
    }

    void mouseWheel(float delta) {
        distance *= qExp(-0.2f * delta);
        distance = qBound(0.1f, distance, 1000.0f);
        updateView();
    }

private:
    void updateProjection() {
        projection.setToIdentity();
        projection.perspective(fov, aspect, 0.01f, 1000.0f);
    }

    void updateView() {
        float ct = qCos(theta), st = qSin(theta), cp = qCos(phi), sp = qSin(phi);
        QVector3D direction(ct * cp, ct * sp, st);
        view.setToIdentity();
        view.lookAt(target - direction * distance, target, viewUp);
    }
};

inline void PostProcessCamera::setViewX() {
    theta = 0;
    phi = static_cast<float>(M_PI);
    viewUp = QVector3D(0, 1, 0);
    updateView();
}

inline void PostProcessCamera::setViewY() {
    theta = 0;
    phi = static_cast<float>(-M_PI / 2);
    viewUp = QVector3D(0, 0, -1);
    updateView();
}

inline void PostProcessCamera::setViewZ() {
    theta = static_cast<float>(-M_PI / 2);
    phi = 0;
    viewUp = QVector3D(0, 1, 0);
    updateView();
}

inline void PostProcessCamera::setViewIsometric() {
    theta = -qAsin(1.0f / qSqrt(3.0f));
    phi = static_cast<float>(5 * M_PI / 4);
    viewUp = QVector3D(0, 1, 0);
    updateView();
}

inline void PostProcessCamera::resetCamera() {
    distance = 8.0f;
    phi = 0.0f;
    theta = qDegreesToRadians(45.0f);
    viewUp = QVector3D(0, 0, 1);
    updateView();
}

#endif // POSTPROCESSCAMERA_H
