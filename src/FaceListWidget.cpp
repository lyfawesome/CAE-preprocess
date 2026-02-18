#include "FaceListWidget.h"
#include <QListWidgetItem>

FaceListWidget::FaceListWidget(QWidget* parent)
    : QWidget(parent)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    
    // 搜索框
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索面...");
    connect(m_searchEdit, &QLineEdit::textChanged, this, &FaceListWidget::onSearchTextChanged);
    layout->addWidget(m_searchEdit);
    
    // 面列表
    m_faceList = new QListWidget(this);
    connect(m_faceList, &QListWidget::itemClicked, this, &FaceListWidget::onFaceItemClicked);
    layout->addWidget(m_faceList);
    
    // 按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    m_selectAllBtn = new QPushButton("全选", this);
    m_clearSelectionBtn = new QPushButton("清除选择", this);
    connect(m_selectAllBtn, &QPushButton::clicked, this, &FaceListWidget::onSelectAll);
    connect(m_clearSelectionBtn, &QPushButton::clicked, this, &FaceListWidget::onClearSelection);
    buttonLayout->addWidget(m_selectAllBtn);
    buttonLayout->addWidget(m_clearSelectionBtn);
    layout->addLayout(buttonLayout);
}

void FaceListWidget::setFaces(const std::vector<FaceData>& faces) {
    m_faces = faces;
    updateFaceList();
}

void FaceListWidget::clear() {
    m_faces.clear();
    m_faceList->clear();
    m_searchEdit->clear();
}

std::vector<int> FaceListWidget::getSelectedFaceIndices() const {
    std::vector<int> indices;
    QList<QListWidgetItem*> items = m_faceList->selectedItems();
    for (QListWidgetItem* item : items) {
        int row = m_faceList->row(item);
        if (row >= 0 && row < static_cast<int>(m_faces.size())) {
            indices.push_back(m_faces[row].index);
        }
    }
    return indices;
}

void FaceListWidget::updateFaceList() {
    m_faceList->clear();
    
    QString searchText = m_searchEdit->text().toLower();
    
    for (const auto& face : m_faces) {
        QString text = QString("面 %1: 中心 (%2, %3, %4)")
            .arg(face.index)
            .arg(face.center.X(), 0, 'f', 2)
            .arg(face.center.Y(), 0, 'f', 2)
            .arg(face.center.Z(), 0, 'f', 2);
        
        if (searchText.isEmpty() || text.toLower().contains(searchText)) {
            QListWidgetItem* item = new QListWidgetItem(text, m_faceList);
            item->setData(Qt::UserRole, face.index);
        }
    }
}

void FaceListWidget::onFaceItemClicked(QListWidgetItem* item) {
    int faceIndex = item->data(Qt::UserRole).toInt();
    emit faceSelected(faceIndex);
    emit selectionChanged();
}

void FaceListWidget::onSearchTextChanged(const QString& text) {
    Q_UNUSED(text);
    updateFaceList();
}

void FaceListWidget::onSelectAll() {
    m_faceList->selectAll();
    emit selectionChanged();
}

void FaceListWidget::onClearSelection() {
    m_faceList->clearSelection();
    emit selectionChanged();
}
