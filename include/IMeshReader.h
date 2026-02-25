#ifndef IMESHREADER_H
#define IMESHREADER_H

#include <QString>
#include <QStringList>
#include "PostProcessMesh.h"

class IMeshReader {
public:
    virtual ~IMeshReader() = default;
    virtual bool read(const QString& path, PostProcessMesh& out) = 0;
    virtual QStringList supportedExtensions() const = 0;
};

#endif // IMESHREADER_H
