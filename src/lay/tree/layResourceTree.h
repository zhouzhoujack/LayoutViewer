#pragma once

#include <QObject>
#include <QIcon>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QTreeView>
#include <QWidget>

#include <functional>
#include <vector>

#include "detail/geoPoint.h"
#include "layTreeModel.h"

namespace lay
{

class LayoutView;

struct ResourceNodeInfo
{
    QVariant id;
    QString name;
    QString description;
    QIcon icon;
    struct Action
    {
        QString id;
        QString label;
    };
    std::vector<Action> context_actions;
    QString double_click_action;
};

class ResourceTree : public QWidget
{
    Q_OBJECT
public:
    using const_iter = TreeModel::const_iter;
    using NodeFactory = std::function<QStandardItem*(const ResourceNodeInfo&)>;

    explicit ResourceTree(QWidget* parent = nullptr);

    static ResourceTree* instance();

    // Generic nodes can carry a stable ID and optional description column.
    QStandardItem* add_node(QStandardItem* parent, const QString& name,
                             const QString& description, const QVariant& id = QVariant());
    // Custom items preserve plugin-specific presentation and item behavior.
    QStandardItem* add_node(QStandardItem* parent, QStandardItem* node,
                             const QString& description = QString());
    bool update_node(QStandardItem* node, const QString& name, const QString& description);
    bool remove_node(QStandardItem* node);
    QStandardItem* find_child_node(QStandardItem* parent, const QVariant& id) const;
    QStandardItem* find_layout_node(int layout_index) const;
    // Synchronizes direct children by ID and order. IDs must be unique within the parent.
    bool sync_child_nodes(QStandardItem* parent, const std::vector<ResourceNodeInfo>& nodes,
                          const NodeFactory& factory = NodeFactory());

    void remove_layout_item(int index);
    void remove_all_layout_items();

    void remove_goto_item(int index);
    void add_goto_item(int id, const geo::DPoint& p);
    void remove_all_goto_items();

    //  Expand an item (show only its direct children, child expand state is preserved)
    void expandItem(const QModelIndex& index);

    //  Collapse an item (and all its children) in the tree view
    void collapseItem(const QModelIndex& index);

    TreeModel* tree_model() { return m_model; }

    const_iter begin() const
    {
        return m_model->begin();
    }

    const_iter end() const
    {
        return m_model->end();
    }

    // void clear();
    // QVariant currentNodeId() const;

signals:
    void nodeActionRequested(const QString& action_id, int layout_index, const QVariant& node_id);

public slots:
    void addLayoutItem(int index);
    void showContextMenu(const QPoint& pos);

private:
    void onItemDoubleClicked(const QModelIndex& index);
    void collapse_other_layout_items(QStandardItem* layout_item);
    bool layout_index_for_node(QStandardItem* node, int& layout_index) const;

    QStandardItem* current_layout_item();
    QStandardItem* current_gotolist_item();

    QTreeView* m_view = nullptr;
    TreeModel* m_model = nullptr;
};


}
