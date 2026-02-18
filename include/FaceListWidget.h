#ifndef FACELISTWIDGET_H
#define FACELISTWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "GeometryReader.h"

class FaceListWidget : public QWidget {
    Q_OBJECT

public:
    explicit FaceListWidget(QWidget* parent = nullptr);
    
    void setFaces(const std::vector<FaceData>& faces);
    void clear();
    std::vector<int> getSelectedFaceIndices() const;

signals:
    void faceSelected(int faceIndex);
    void selectionChanged();

private slots:
    void onFaceItemClicked(QListWidgetItem* item);
    void onSearchTextChanged(const QString& text);
    void onSelectAll();
    void onClearSelection();

private:
    QLineEdit* m_searchEdit;
    QListWidget* m_faceList;
    QPushButton* m_selectAllBtn;
    QPushButton* m_clearSelectionBtn;
    
    std::vector<FaceData> m_faces;
    
    void updateFaceList();
};

#endif // FACELISTWIDGET_H
