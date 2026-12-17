#include "layTreeModel.h"

#include "layTreeItem.h"

namespace lay
{

TreeModel::TreeModel(QObject *parent) : QStandardItemModel(parent)
{
    setColumnCount(2);
    setHorizontalHeaderLabels({"Object", "Description"});

    auto item = new LayoutListItem();
    m_top = item;
    appendRow(m_top);
}

void TreeModel::removeAllLayoutItem()
{
    while (m_top->rowCount() > 0)
    {
        removeNode(m_top->child(m_top->rowCount() - 1, 0));
    }
    m_layout_data.clear();
}

void TreeModel::addLayoutItem(int index, const QString &s, const QString &path)
{
    auto item = new LayoutItem(s);
    item->setData(index);
    addNode(m_top, item, path);
    m_layout_data.emplace(index, s);

}

QStandardItem *TreeModel::find_layout_item(int index)
{
    QStandardItem *find{0};
    for (int row = 0; row < m_top->rowCount(); ++row)
    {
        QStandardItem *item = m_top->child(row, 0);

        if (!item)
        {
            continue;
        }

        if (item->data().toInt() == index)
        {
            find = item;
        }
    }
    return find;
}

QStandardItem *TreeModel::addNode(QStandardItem *parent, QStandardItem *node,
                                  const QString &description)
{
    if (!parent || !node)
    {
        return nullptr;
    }

    if (parent->column() != 0)
    {
        parent = itemFromIndex(parent->index().siblingAtColumn(0));
    }
    if (!parent)
    {
        return nullptr;
    }

    node->setEditable(false);
    if (node->data().isValid())
    {
        node->setData(node->data(), NodeIdRole);
    }
    auto *description_item = new QStandardItem(description);
    description_item->setEditable(false);

    QList<QStandardItem*> row;
    row << node << description_item;
    parent->appendRow(row);
    return node;
}

bool TreeModel::updateNode(QStandardItem *node, const QString &name,
                           const QString &description)
{
    if (!node || node->model() != this)
    {
        return false;
    }
    if (node->column() != 0)
    {
        node = itemFromIndex(node->index().siblingAtColumn(0));
    }
    if (!node)
    {
        return false;
    }

    const QModelIndex index = node->index();
    const QModelIndex description_index = index.siblingAtColumn(1);
    QStandardItem *description_item = itemFromIndex(description_index);
    if (!description_item)
    {
        description_item = new QStandardItem();
        description_item->setEditable(false);
        if (node->parent())
        {
            node->parent()->setChild(node->row(), 1, description_item);
        }
        else
        {
            setItem(node->row(), 1, description_item);
        }
    }

    node->setText(name);
    description_item->setText(description);
    return true;
}

bool TreeModel::removeNode(QStandardItem *node)
{
    if (!node || node == m_top || node->model() != this)
    {
        return false;
    }
    if (node->column() != 0)
    {
        node = itemFromIndex(node->index().siblingAtColumn(0));
    }
    if (!node || node == m_top)
    {
        return false;
    }

    if (node->parent())
    {
        node->parent()->removeRow(node->row());
        return true;
    }
    return removeRow(node->row());
}

QStandardItem *TreeModel::findChildNode(QStandardItem *parent, const QVariant &id) const
{
    if (!parent)
    {
        return nullptr;
    }
    if (parent->column() != 0)
    {
        parent = itemFromIndex(parent->index().siblingAtColumn(0));
    }
    if (!parent)
    {
        return nullptr;
    }

    for (int row = 0; row < parent->rowCount(); ++row)
    {
        QStandardItem *item = parent->child(row, 0);
        if (item && id.isValid() && item->data(NodeIdRole) == id)
        {
            return item;
        }
    }
    return nullptr;
}

QStandardItem *TreeModel::addGotoListItem(QStandardItem *parent)
{
    for (int row = 0; row < parent->rowCount(); ++row)
    {
        QStandardItem *item = parent->child(row, 0);

        if (dynamic_cast<GotoListItem *>(item))
        {
            return item;
        }
    }

    auto item = new GotoListItem();
    addNode(parent, item);
    return item;
}

void TreeModel::removeLayoutItem(int index)
{
    for (int row = 0; row < m_top->rowCount(); ++row)
    {
        QStandardItem *item = m_top->child(row, 0);

        if (!item)
        {
            continue;
        }

        if (item->data().toInt() == index)
        {
            const int layout_index = item->data().toInt();
            removeNode(item);
            m_layout_data.erase(layout_index);
            break;
        }
    }
}

void TreeModel::removeLayoutItem(QStandardItem *item)
{
    if (!item)
    {
        return;
    }

    if (item->parent() == m_top)
    {
        m_layout_data.erase(item->data().toInt());
    }
    removeNode(item);
}

QModelIndex TreeModel::topIndex() const
{
    return m_top->index();
}

QList<QStandardItem *> TreeModel::createRow(const QString &name, TreeNodeType type, const QVariant &nodeId) const
{
    auto *nameItem = new QStandardItem(name);
    auto *typeItem = new QStandardItem(nodeTypeText(type));

    nameItem->setEditable(true);
    typeItem->setEditable(false);

    nameItem->setData(static_cast<int>(type), NodeTypeRole);

    nameItem->setData(nodeId, NodeIdRole);

    typeItem->setData(static_cast<int>(type), NodeTypeRole);

    return {nameItem, typeItem};
}

QStandardItem *TreeModel::addRootNode(const QString &name, TreeNodeType type, const QVariant &nodeId)
{
    const QList<QStandardItem *> row = createRow(name, type, nodeId);

    appendRow(row);

    return row.first();
}

QStandardItem *TreeModel::addChildNode(QStandardItem *parentItem, const QString &name, TreeNodeType type,
                                       const QVariant &nodeId)
{
    if (!parentItem)
    {
        return nullptr;
    }

    if (parentItem->column() != 0)
    {
        parentItem = itemFromIndex(parentItem->index().siblingAtColumn(0));
    }

    const QList<QStandardItem *> row = createRow(name, type, nodeId);

    parentItem->appendRow(row);

    return row.first();
}

QStandardItem *TreeModel::itemFromModelIndex(const QModelIndex &index) const
{
    if (!index.isValid())
    {
        return nullptr;
    }

    const QModelIndex firstColumnIndex = index.siblingAtColumn(0);

    return itemFromIndex(firstColumnIndex);
}

bool TreeModel::removeNode(const QModelIndex &index)
{
    return removeNode(itemFromModelIndex(index));
}

bool TreeModel::renameNode(const QModelIndex &index, const QString &name)
{
    QStandardItem *item = itemFromModelIndex(index);

    if (!item)
    {
        return false;
    }

    const QModelIndex detail_index = item->index().siblingAtColumn(1);
    const QStandardItem *detail = itemFromIndex(detail_index);
    return updateNode(item, name, detail ? detail->text() : QString());
}

TreeNodeType TreeModel::nodeType(const QModelIndex &index) const
{
    QStandardItem *item = itemFromModelIndex(index);

    if (!item)
    {
        // return TreeNodeType::Folder;
    }

    return static_cast<TreeNodeType>(item->data(NodeTypeRole).toInt());
}

QVariant TreeModel::nodeId(const QModelIndex &index) const
{
    QStandardItem *item = itemFromModelIndex(index);

    return item ? item->data(NodeIdRole) : QVariant();
}

QStandardItem *TreeModel::findById(const QVariant &nodeId) const
{
    QStandardItem *root = invisibleRootItem();

    return findByIdRecursive(root, nodeId);
}

QStandardItem *TreeModel::findByIdRecursive(QStandardItem *parentItem, const QVariant &nodeId) const
{
    if (!parentItem)
    {
        return nullptr;
    }

    for (int row = 0; row < parentItem->rowCount(); ++row)
    {
        QStandardItem *child = parentItem->child(row, 0);

        if (!child)
        {
            continue;
        }

        if (child->data(NodeIdRole) == nodeId)
        {
            return child;
        }

        QStandardItem *result = findByIdRecursive(child, nodeId);

        if (result)
        {
            return result;
        }
    }

    return nullptr;
}

QString TreeModel::nodeTypeText(TreeNodeType type)
{
    // switch (type) {
    //   case TreeNodeType::Project:
    //     return tr("工程");

    //   case TreeNodeType::Folder:
    //     return tr("文件夹");

    //   case TreeNodeType::File:
    //     return tr("文件");
    // }

    return {};
}

} // namespace lay
