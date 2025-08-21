#include "directorysortproxymodel.h"

DirectorySortProxyModel::DirectorySortProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

bool DirectorySortProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    QFileSystemModel *model = qobject_cast<QFileSystemModel*>(sourceModel());
    if (!model)
        return QSortFilterProxyModel::lessThan(source_left, source_right);

    QFileInfo leftFileInfo = model->fileInfo(source_left);
    QFileInfo rightFileInfo = model->fileInfo(source_right);

    // 1. ".." siempre va primero
    if (leftFileInfo.fileName() == "..") return true;
    if (rightFileInfo.fileName() == "..") return false;

    // 2. Directorios antes que archivos
    bool isLeftDir = leftFileInfo.isDir();
    bool isRightDir = rightFileInfo.isDir();

    if (isLeftDir && !isRightDir) return true;
    if (!isLeftDir && isRightDir) return false;

    // 3. Orden alfabético para elementos del mismo tipo
    return leftFileInfo.fileName().localeAwareCompare(rightFileInfo.fileName()) < 0;
}
