#pragma once

#include <QTableWidget>

class ReorderTable : public QTableWidget {
    Q_OBJECT

public:
    /// Creates a table whose rows can be dragged to another position; the rows themselves are not moved, the owner
    /// rebuilds the table after rowMoved.
    ReorderTable(int rows, int columns, QWidget *parent = nullptr);

signals:
    /// Emitted when the row at `from` was dropped so that it now belongs at index `to`.
    void rowMoved(int from, int to);

protected:
    /// Computes the target index from the drop indicator, emits rowMoved and accepts the drop as copy so the view
    /// does not remove the source row.
    void dropEvent(QDropEvent *event) override;
};
