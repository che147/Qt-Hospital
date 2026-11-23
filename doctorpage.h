#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QSqlRelationalTableModel;
class QTableView;
class QLabel;

/**
 * 医生管理页：直接编辑表格增删改。
 * 用 QSqlRelationalTableModel + QSqlRelationalDelegate，科室列自动变成下拉框，
 * 显示的是科室名称，写库写的是科室 ID。
 */
class DoctorPage : public QWidget
{
    Q_OBJECT
public:
    explicit DoctorPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void statusMessage(const QString &text);

private slots:
    void onAdd();
    void onDelete();
    void onSave();
    void onRevert();

private:
    void updateCountLabel();

    QSqlRelationalTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_count = nullptr;
};

#endif // DOCTORPAGE_H
