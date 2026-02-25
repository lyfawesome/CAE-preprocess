#ifndef OBJREADER_H
#define OBJREADER_H

#include "IMeshReader.h"

class ObjReader : public IMeshReader {
public:
    bool read(const QString& path, PostProcessMesh& out) override;
    QStringList supportedExtensions() const override;
};

#endif // OBJREADER_H
