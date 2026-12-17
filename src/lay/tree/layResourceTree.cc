#include "layResourceTree.h"
#include "detail/utilsInternational.h"

#include <QFileInfo>
#include <QHeaderView>
#include <QVBoxLayout>

#include "layTreeItem.h"

#include "layLayoutView.h"
#include "layMainWindow.h"
#include "tlInternational.h"

namespace lay{

static ResourceTree* s_inst=0;

// -----------------------------------------------------------------------------
//  ResourceTree implementation

ResourceTree::ResourceTree(QWidget* parent)
    : QWidget(parent), m_view(new QTreeView(this)), m_model(new TreeModel(this))
{
    m_view->setModel(m_model);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);

    m_view->setColumnWidth(0, 160);
    m_view->setColumnWidth(1, 100);

    connect(m_view, &QTreeView::customContextMenuRequested, this, &ResourceTree::showContextMenu);
    connect(m_view, &QTreeView::doubleClicked, this, &ResourceTree::onItemDoubleClicked);

    m_view->setUniformRowHeights(true);
    m_view->setAnimated(true);
    m_view->setIndentation(16);
    m_view->setIconSize(QSize(18, 18));
    // m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    //  the double-click is handled in onItemDoubleClicked - disable the built-in
    //  toggle (default is true) so it cannot collapse the item again afterwards
    m_view->setExpandsOnDoubleClick(false);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_view->header()->setStretchLastSection(true);
    m_view->header()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_view->setStyleSheet(
        "QTreeView {"
        "    background-color: #ffffff;"
        "    border: none;"
        "    outline: 0;"
        "    font-size: 10pt;"
        "    show-decoration-selected: 1;"
        "}"
        "QTreeView::item {"
        "    height: 28px;"
        "    margin: 1px 3px;"
        "    padding-left: 4px;"
        "    padding-right: 8px;"
        "    border-radius: 6px;"
        "    color: #2c3e50;"
        "    background-color: transparent;"
        "}"
        "QTreeView::item:hover {"
        "    background-color: #eaf0f8;"
        "}"
        "QTreeView::item:selected {"
        "    background-color: #cce4ff;"
        "    color: #123c74;"
        "}"
        "QTreeView::item:selected:active {"
        "    background-color: #cce4ff;"
        "}"
        "QHeaderView::section {"
        "    background-color: #ffffff;"
        "    color: #5a6572;"
        "    border: none;"
        "    border-bottom: 1px solid #d8dfe8;"
        "    border-right: 1px solid #e3e8ef;"
        "    padding: 6px 8px;"
        "    font-size: 9pt;"
        "    font-weight: 600;"
        "}"
        "QScrollBar:vertical {"
        "    background: transparent;"
        "    width: 10px;"
        "    margin: 0;"
        "}"
        "QScrollBar::handle:vertical {"
        "    background: #c3ccd8;"
        "    min-height: 30px;"
        "    border-radius: 5px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "    background: #a9b4c2;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "    height: 0;"
        "}"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
        "    background: transparent;"
        "}"
        );

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    // connect(m_controller, &ResourceTreeController::resourceActivated, this,
    //         &ResourceTree::resourceActivated);

    // connect(m_controller, &ResourceTreeController::resourceRemoved, this,
    //         &ResourceTree::resourceRemoved);

    // connect(m_controller, &ResourceTreeController::resourceRenamed, this,
    //         &ResourceTree::resourceRenamed);

    // connect(m_view->selectionModel(), &QItemSelectionModel::currentChanged, this,
    //         [this](const QModelIndex& current, const QModelIndex&) {
    //           if (!current.isValid()) {
    //             emit currentResourceChanged({});
    //             return;
    //           }

    //           emit currentResourceChanged(
    //               m_model->nodeId(current.siblingAtColumn(0)));
    //         });
    s_inst = this;
}

ResourceTree *ResourceTree::instance()
{
    return s_inst;
}

QStandardItem *ResourceTree::add_node(QStandardItem *parent, const QString &name,
                                      const QString &description, const QVariant &id)
{
    if (!parent)
    {
        return nullptr;
    }

    auto *node = new TreeItemBase(name);
    node->setData(id);
    return add_node(parent, node, description);
}

QStandardItem *ResourceTree::add_node(QStandardItem *parent, QStandardItem *node,
                                      const QString &description)
{
    QStandardItem *added = m_model->addNode(parent, node, description);
    if (added && parent)
    {
        m_view->expand(parent->index());
        if (parent->parent())
        {
            m_view->expand(parent->parent()->index());
        }
    }
    return added;
}

bool ResourceTree::update_node(QStandardItem *node, const QString &name,
                               const QString &description)
{
    return m_model->updateNode(node, name, description);
}

bool ResourceTree::remove_node(QStandardItem *node)
{
    return m_model->removeNode(node);
}

QStandardItem *ResourceTree::find_child_node(QStandardItem *parent, const QVariant &id) const
{
    return m_model->findChildNode(parent, id);
}

QStandardItem *ResourceTree::find_layout_node(int layout_index) const
{
    return m_model->find_layout_item(layout_index);
}

bool ResourceTree::sync_child_nodes(QStandardItem *parent,
                                    const std::vector<ResourceNodeInfo> &nodes,
                                    const NodeFactory &factory)
{
    if (!parent || parent->model() != m_model)
    {
        return false;
    }

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (!nodes[i].id.isValid())
        {
            return false;
        }

        for (size_t j = 0; j < i; ++j)
        {
            if (nodes[i].id == nodes[j].id)
            {
                return false;
            }
        }

        for (size_t action_index = 0; action_index < nodes[i].context_actions.size(); ++action_index)
        {
            const ResourceNodeInfo::Action& action = nodes[i].context_actions[action_index];
            if (action.id.isEmpty() || action.label.isEmpty())
            {
                return false;
            }
            for (size_t previous_action = 0; previous_action < action_index; ++previous_action)
            {
                if (action.id == nodes[i].context_actions[previous_action].id)
                {
                    return false;
                }
            }
        }
    }

    for (int row = 0; row < parent->rowCount(); ++row)
    {
        QStandardItem *item = parent->child(row, 0);
        if (!item || !item->data(TreeModel::NodeIdRole).isValid())
        {
            return false;
        }

        for (int previous_row = 0; previous_row < row; ++previous_row)
        {
            if (item->data(TreeModel::NodeIdRole) ==
                parent->child(previous_row, 0)->data(TreeModel::NodeIdRole))
            {
                return false;
            }
        }
    }

    std::vector<QStandardItem*> new_items(nodes.size(), nullptr);
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (find_child_node(parent, nodes[i].id))
        {
            continue;
        }

        QStandardItem *item = factory ? factory(nodes[i]) : new TreeItemBase(nodes[i].name);
        if (!item)
        {
            for (QStandardItem *created : new_items)
            {
                delete created;
            }
            return false;
        }
        item->setText(nodes[i].name);
        item->setData(nodes[i].id);
        new_items[i] = item;
    }

    for (int row = parent->rowCount() - 1; row >= 0; --row)
    {
        QStandardItem *item = parent->child(row, 0);
        bool retained = false;
        for (const ResourceNodeInfo& info : nodes)
        {
            if (item->data(TreeModel::NodeIdRole) == info.id)
            {
                retained = true;
                break;
            }
        }
        if (!retained)
        {
            remove_node(item);
        }
    }

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (new_items[i])
        {
            if (!m_model->addNode(parent, new_items[i], nodes[i].description))
            {
                delete new_items[i];
                for (size_t j = i + 1; j < new_items.size(); ++j)
                {
                    delete new_items[j];
                }
                return false;
            }
            new_items[i] = nullptr;
        }
    }

    for (int row = 0; row < int(nodes.size()); ++row)
    {
        QStandardItem *item = parent->child(row, 0);
        if (!item || item->data(TreeModel::NodeIdRole) != nodes[size_t(row)].id)
        {
            int target_row = row + 1;
            while (target_row < parent->rowCount())
            {
                QStandardItem *candidate = parent->child(target_row, 0);
                if (candidate && candidate->data(TreeModel::NodeIdRole) == nodes[size_t(row)].id)
                {
                    break;
                }
                ++target_row;
            }
            if (target_row == parent->rowCount())
            {
                return false;
            }

            const QList<QStandardItem*> moved_row = parent->takeRow(target_row);
            parent->insertRow(row, moved_row);
            item = parent->child(row, 0);
        }

        QStandardItem *description_item = parent->child(row, 1);
        if (item->text() != nodes[size_t(row)].name ||
            !description_item || description_item->text() != nodes[size_t(row)].description)
        {
            if (!update_node(item, nodes[size_t(row)].name, nodes[size_t(row)].description))
            {
                return false;
            }
        }

        QVariantList context_actions;
        for (const ResourceNodeInfo::Action& action : nodes[size_t(row)].context_actions)
        {
            QVariantMap action_data;
            action_data.insert(QStringLiteral("id"), action.id);
            action_data.insert(QStringLiteral("label"), action.label);
            context_actions.push_back(action_data);
        }
        if (item->data(TreeModel::NodeContextActionsRole) != context_actions)
        {
            item->setData(context_actions, TreeModel::NodeContextActionsRole);
        }
        if (item->data(TreeModel::NodeDoubleClickActionRole) != nodes[size_t(row)].double_click_action)
        {
            item->setData(nodes[size_t(row)].double_click_action, TreeModel::NodeDoubleClickActionRole);
        }
        if (item->icon().cacheKey() != nodes[size_t(row)].icon.cacheKey())
        {
            item->setIcon(nodes[size_t(row)].icon);
        }
    }

    m_view->expand(parent->index());
    if (parent->parent())
    {
        m_view->expand(parent->parent()->index());
    }
    return true;
}

void ResourceTree::remove_layout_item(int index)
{
    m_model->removeLayoutItem(index);
}

void ResourceTree::remove_all_layout_items()
{
    m_model->removeAllLayoutItem();
}

void ResourceTree::remove_goto_item(int index)
{
    auto current = current_gotolist_item();
    remove_node(find_child_node(current, index));
}

void ResourceTree::add_goto_item(int id, const geo::DPoint &p)
{
    auto current = current_layout_item();
    if (!current)
    {
        return;
    }

    auto goto_list = m_model->addGotoListItem(current);
    auto* item = new GotoItem("G" + QString::number(id));
    item->setData(id);
    add_node(goto_list, item, geo::to_qstring(p.to_string()));
}

void ResourceTree::remove_all_goto_items()
{
    auto current = current_gotolist_item();
    remove_node(current);
}

void ResourceTree::addLayoutItem(int index)
{
    lay::LayoutView* view = lay::MainWindow::instance()->view(index);

    //  first column: the file name
    std::string title = view->title();

    //  second column: the path without the file name (directory)
    std::string path;
    if (view->cellviews() > 0)
    {
        int cv_index = view->active_cellview_index();
        if (cv_index < 0 || cv_index >= int(view->cellviews()))
        {
            cv_index = 0;
        }
        path = view->cellview(cv_index)->filename();
    }
    QString dir = QFileInfo(geo::to_qstring(path)).path();

    m_model->addLayoutItem(index, geo::to_qstring(title), dir);
    m_view->expand(m_model->topIndex());
}

void ResourceTree::showContextMenu(const QPoint& pos)
{
    const QModelIndex index = m_view->indexAt(pos);

    if (index.isValid())
    {
        m_view->setCurrentIndex(index);
    }

    QModelIndex nodeIndex = index.siblingAtColumn(0);
    QStandardItem* item = m_model->itemFromIndex(nodeIndex);
    if (!item)
    {
        return;
    }

    const QVariantList context_actions = item->data(TreeModel::NodeContextActionsRole).toList();
    if (!context_actions.isEmpty())
    {
        int layout_index = -1;
        const QVariant node_id = item->data(TreeModel::NodeIdRole);
        if (!node_id.isValid() || !layout_index_for_node(item, layout_index))
        {
            return;
        }

        QMenu menu;
        for (const QVariant& action_value : context_actions)
        {
            const QVariantMap action = action_value.toMap();
            const QString action_id = action.value(QStringLiteral("id")).toString();
            const QString label = action.value(QStringLiteral("label")).toString();
            if (action_id.isEmpty() || label.isEmpty())
            {
                continue;
            }

            QAction* menu_action = menu.addAction(label);
            connect(menu_action, &QAction::triggered, this, [this, action_id, layout_index, node_id]() {
                emit nodeActionRequested(action_id, layout_index, node_id);
            });
        }

        if (!menu.isEmpty())
        {
            menu.exec(m_view->viewport()->mapToGlobal(pos));
        }
        return;
    }

    TreeItemBase* base = dynamic_cast<TreeItemBase*>(item);
    if (base)
    {
        QMenu menu;
        base->contextMenu(menu);
        menu.exec(m_view->viewport()->mapToGlobal(pos));
    }
}

void ResourceTree::onItemDoubleClicked(const QModelIndex& index)
{
    QModelIndex nodeIndex = index.siblingAtColumn(0);
    QStandardItem* item = m_model->itemFromIndex(nodeIndex);

    //  the layout item is handled by the tree itself: activate the layout,
    //  expand it and collapse the other layout items.
    if (LayoutItem* layout_item = dynamic_cast<LayoutItem*>(item))
    {
        const int layout_index = layout_item->data().toInt();
        lay::MainWindow::instance()->select_view(layout_index);
        expandItem(nodeIndex);
        collapse_other_layout_items(layout_item);
        return;
    }

    if (item)
    {
        const QString action_id = item->data(TreeModel::NodeDoubleClickActionRole).toString();
        int layout_index = -1;
        const QVariant node_id = item->data(TreeModel::NodeIdRole);
        if (!action_id.isEmpty() && node_id.isValid() && layout_index_for_node(item, layout_index))
        {
            emit nodeActionRequested(action_id, layout_index, node_id);
            return;
        }
    }

    //  other item types get the chance to react through their virtual handler
    TreeItemBase* base = dynamic_cast<TreeItemBase*>(item);
    if (base)
    {
        base->onDoubleClick(nodeIndex.column());
    }
}

bool ResourceTree::layout_index_for_node(QStandardItem* node, int& layout_index) const
{
    QStandardItem* root = m_model->item(0, 0);
    while (node && node->parent() && node->parent() != root)
    {
        node = node->parent();
    }

    if (!node || node->parent() != root)
    {
        return false;
    }

    bool ok = false;
    const int index = node->data().toInt(&ok);
    if (!ok)
    {
        return false;
    }

    layout_index = index;
    return true;
}

void ResourceTree::collapse_other_layout_items(QStandardItem* layout_item)
{
    QStandardItem* parent_item = layout_item->parent();
    if (!parent_item)
    {
        return;
    }

    for (int row = 0; row < parent_item->rowCount(); ++row)
    {
        QStandardItem* item = parent_item->child(row);
        if (item && item != layout_item)
        {
            collapseItem(item->index());
        }
    }
}

void ResourceTree::expandItem(const QModelIndex& index)
{
    if (index.isValid())
    {
        //  only reveal the direct children - do not expand the children,
        //  their own expand/collapse state is preserved.
        m_view->expand(index);
    }
}

void ResourceTree::collapseItem(const QModelIndex& index)
{
    if (index.isValid())
    {
        m_view->collapse(index);
    }
}

QStandardItem *ResourceTree::current_layout_item()
{
    if (!lay::MainWindow::instance())
    {
        return nullptr;
    }
    lay::LayoutView* view = lay::MainWindow::instance()->current_view();
    int index = lay::MainWindow::instance()->index_of(view);
    return m_model->find_layout_item(index);
}

QStandardItem *ResourceTree::current_gotolist_item()
{
    QStandardItem * gotolist{0};
    auto current = current_layout_item();
    if (!current)
    {
        return nullptr;
    }
    for(int i=0; i < current->rowCount(); ++i){
        QStandardItem * item = current->child(i);
        if (dynamic_cast<GotoListItem *>(item))
        {
            gotolist = item;
            break;
        }
    }
    return gotolist;
}

// void ResourceTree::clear() { m_model->clearResources(); }

// QModelIndex ResourceTree::currentNodeIndex() const {
//   const QModelIndex index = m_view->currentIndex();

//   if (!index.isValid()) {
//     return {};
//   }

//   return index.siblingAtColumn(0);
// }

// QVariant ResourceTree::currentNodeId() const {
//   return m_model->nodeId(currentNodeIndex());
// }

// QString ResourceTree::currentResourcePath() const {
//   return m_model->resourcePath(currentNodeIndex());
// }

// ResourceNodeType ResourceTree::currentNodeType() const {
//   return m_model->nodeType(currentNodeIndex());
// }

// bool ResourceTree::selectNode(const QVariant& id) {
//   QStandardItem* item = m_model->findById(id);

//   if (!item) {
//     return false;
//   }

//   QModelIndex index = item->index();

//   QModelIndex parentIndex = index.parent();

//   while (parentIndex.isValid()) {
//     m_view->expand(parentIndex);
//     parentIndex = parentIndex.parent();
//   }

//   m_view->setCurrentIndex(index);
//   m_view->scrollTo(index);

//   return true;
// }

// bool ResourceTree::addResource(const QVariant& parentId,
//                                const ResourceData& resource) {
//   QStandardItem* parentItem = m_model->findById(parentId);

//   if (!parentItem) {
//     return false;
//   }

//   QStandardItem* item = m_model->addChildResource(parentItem, resource);

//   if (!item) {
//     return false;
//   }

//   m_view->expand(parentItem->index());

//   return true;
// }

// bool ResourceTree::removeResource(const QVariant& id) {
//   QStandardItem* item = m_model->findById(id);

//   if (!item) {
//     return false;
//   }

//   return m_model->removeResource(item->index());
// }


}
