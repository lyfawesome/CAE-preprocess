#include "MeshReaderRegistry.h"
#include "ObjReader.h"
#include <QDebug>
#include <QFileInfo>

MeshReaderRegistry::MeshReaderRegistry() {
    registerReader("obj", new ObjReader());
}

MeshReaderRegistry::~MeshReaderRegistry() {
    for (auto* r : m_readers) {
        delete r;
    }
    m_readers.clear();
}

void MeshReaderRegistry::registerReader(const QString& extension, IMeshReader* reader) {
    QString ext = extension.toLower();
    if (ext.startsWith('.')) ext = ext.mid(1);
    if (m_readers.contains(ext)) {
        delete m_readers[ext];
    }
    m_readers[ext] = reader;
}

bool MeshReaderRegistry::load(const QString& path, PostProcessMesh& out) const {
    qDebug() << "[MeshReaderRegistry] load: start, path =" << path;
    QFileInfo info(path);
    QString ext = info.suffix().toLower();
    qDebug() << "[MeshReaderRegistry] load: suffix =" << ext;
    auto it = m_readers.find(ext);
    if (it == m_readers.end()) {
        qDebug() << "[MeshReaderRegistry] load: no reader for extension";
        return false;
    }
    qDebug() << "[MeshReaderRegistry] load: calling reader->read";
    bool ok = (*it)->read(path, out);
    qDebug() << "[MeshReaderRegistry] load: reader->read returned" << ok << ", out.vertices.size() =" << out.vertices.size();
    return ok;
}

QStringList MeshReaderRegistry::supportedFilters() const {
    QStringList list;
    for (auto it = m_readers.constBegin(); it != m_readers.constEnd(); ++it) {
        list << QString("*.%1").arg(it.key());
    }
    return list;
}
