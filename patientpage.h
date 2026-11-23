#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>

class QSqlTableModel;
class QTableView;
class QLineEdit;
class QLabel;
class QToolBar;

/**
 * 患者管理页：查询、新增、修改、删除。
 * 数据层用 QSqlTableModel（Model），表格是 QTableView（View），
 * 本类只负责把两者接起来并处理交互（Controller）。
 */
class PatientPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientPage(QWidget *parent = nullptr);

    void refresh();
    void focusSearch();

signals:
    void statusMessage(const QString &text);

private slots:
    void onSearch();
    void onResetSearch();
    void onAdd();
    void onEdit();
    void onDelete();
    void onSelectionChanged();

private:
    void setupModel();
    void setupView();
    void updateCountLabel();
    int  currentRow() const;
    QString generateId() const;
    void selectById(const QString &id);

    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_count = nullptr;
    QToolBar *m_toolbar = nullptr;
};

#endif // PATIENTPAGE_H
