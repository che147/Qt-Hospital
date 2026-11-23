#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QSqlQueryModel;
class QTableView;
class QLabel;

/**
 * 操作记录页：只读展示 History 表，联表显示操作人姓名。
 * 用 QSqlQueryModel 直接承载自定义 SQL，体现 QSqlQuery 通用查询的用法。
 */
class HistoryPage : public QWidget
{
    Q_OBJECT
public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void statusMessage(const QString &text);

private:
    QSqlQueryModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_count = nullptr;
};

#endif // HISTORYPAGE_H
