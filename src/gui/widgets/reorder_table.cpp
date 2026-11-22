#include "reorder_table.h"

#include <QDropEvent>

ReorderTable::ReorderTable(int rows, int columns, QWidget *parent) : QTableWidget(rows, columns, parent) {
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    setDragDropMode(QAbstractItemView::InternalMove);
    setDragDropOverwriteMode(false);
}

void ReorderTable::dropEvent(QDropEvent *event) {
    const int from = currentRow();
    const QModelIndex target = indexAt(event->position().toPoint());
    int to = rowCount();
    if (target.isValid()) {
        to = dropIndicatorPosition() == QAbstractItemView::BelowItem ? target.row() + 1 : target.row();
    }
    if (from > -1 && to > from) {
        --to;
    }
    event->setDropAction(Qt::CopyAction);
    event->accept();
    if (from > -1 && from != to) {
        emit rowMoved(from, to);
    }
}
