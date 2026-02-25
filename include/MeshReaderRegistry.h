#ifndef MESHREADERREGISTRY_H
#define MESHREADERREGISTRY_H

#include <QString>
#include <QMap>
#include "PostProcessMesh.h"
#include "IMeshReader.h"

class MeshReaderRegistry {
public:
    MeshReaderRegistry();
    ~MeshReaderRegistry();
    void registerReader(const QString& extension, IMeshReader* reader);
    bool load(const QString& path, PostProcessMesh& out) const;
    QStringList supportedFilters() const;

private:
    QMap<QString, IMeshReader*> m_readers;
};

#endif // MESHREADERREGISTRY_H
