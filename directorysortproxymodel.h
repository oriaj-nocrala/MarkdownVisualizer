#ifndef DIRECTORYSORTPROXYMODEL_H
#define DIRECTORYSORTPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QFileSystemModel>

class DirectorySortProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DirectorySortProxyModel(QObject *parent = nullptr);

protected:
    bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
};

#endif // DIRECTORYSORTPROXYMODEL_H
