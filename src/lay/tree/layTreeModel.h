#pragma once

#include <QStandardItemModel>

#include <map>
namespace lay{

enum class TreeNodeType
{
    LayoutList
};

class TreeModel : public QStandardItemModel
{
    Q_OBJECT

public:
    enum DataRole
    {
        NodeTypeRole = Qt::UserRole + 1,
        NodeIdRole,
        FilePathRole,
        NodeContextActionsRole,
        NodeDoubleClickActionRole
    };

    using LayoutMap = std::map<int, QString>;
    using const_iter = LayoutMap::const_iterator;

    const_iter begin() const
    {
        return m_layout_data.begin();
    }

    const_iter end() const
    {
        return m_layout_data.end();
    }

    explicit TreeModel(QObject* parent = nullptr);

    void addLayoutItem(int index, const QString& s, const QString& path = QString());
    QStandardItem* find_layout_item(int index);

    QStandardItem* addNode(QStandardItem* parent, QStandardItem* node,
                           const QString& description = QString());
    bool updateNode(QStandardItem* node, const QString& name, const QString& description);
    bool removeNode(QStandardItem* node);
    QStandardItem* findChildNode(QStandardItem* parent, const QVariant& id) const;

    QStandardItem* addGotoListItem(QStandardItem* parent);


    QModelIndex topIndex() const;

    QStandardItem* addRootNode(const QString& name, TreeNodeType type, const QVariant& nodeId = {});

    QStandardItem* addChildNode(QStandardItem* parentItem, const QString& name, TreeNodeType type,
                                const QVariant& nodeId = {});

    QStandardItem* itemFromModelIndex(const QModelIndex& index) const;

    QStandardItem* findById(const QVariant& nodeId) const;

    bool removeNode(const QModelIndex& index);

    bool renameNode(const QModelIndex& index, const QString& name);

    TreeNodeType nodeType(const QModelIndex& index) const;

    QVariant nodeId(const QModelIndex& index) const;

public slots:
    void removeAllLayoutItem();
    void removeLayoutItem(int index);
    void removeLayoutItem(QStandardItem *item);

private:
    QList<QStandardItem*> createRow(const QString& name, TreeNodeType type,
                                    const QVariant& nodeId) const;

    QStandardItem* findByIdRecursive(QStandardItem* parentItem, const QVariant& nodeId) const;

    static QString nodeTypeText(TreeNodeType type);

    LayoutMap m_layout_data;
    QStandardItem* m_top;
};

}
