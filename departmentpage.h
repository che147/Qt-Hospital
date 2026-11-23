#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QSqlTableModel;
class QTableView;
class QLabel;

/** 科室管理页：表格内直接增删改，保存后写库 */
class DepartmentPage : public QWidget
{
    Q_OBJECT
public:
    explicit DepartmentPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void statusMessage(const QString &text);

private slots:
    void onAdd();
    void onDelete();
    void onSave();

private:
    void updateCountLabel();

    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_count = nullptr;
};

#endif // DEPARTMENTPAGE_H
