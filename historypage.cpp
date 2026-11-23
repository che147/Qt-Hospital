#include "historypage.h"

#include <QAction>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    m_model = new QSqlQueryModel(this);

    m_view = new QTableView(this);
    m_view->setObjectName("tableHistory");
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);

    auto *toolbar = new QToolBar(this);
    toolbar->setObjectName("pageToolBar");
    toolbar->setMovable(false);
    QAction *actRefresh = toolbar->addAction(QStringLiteral("刷新"));

    m_count = new QLabel(this);
    m_count->setObjectName("countLabel");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);
    root->addWidget(toolbar);
    root->addWidget(m_view, 1);
    root->addWidget(m_count);

    connect(actRefresh, &QAction::triggered, this, &HistoryPage::refresh);

    refresh();
}

void HistoryPage::refresh()
{
    m_model->setQuery("SELECT h.ID, h.TIMESTAMP, IFNULL(u.FULLNAME, '（未登录）') AS OPERATOR, h.EVENT "
                      "FROM History h LEFT JOIN \"User\" u ON u.ID = h.USER_ID "
                      "ORDER BY h.ID DESC",
                      QSqlDatabase::database("hospital_conn"));

    if (m_model->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("读取操作记录失败"),
                             m_model->lastError().text());
        return;
    }

    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("序号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("时间"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("操作人"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("操作内容"));

    // 列宽必须等 setQuery 之后设，否则此时列数还是 0，设置会被忽略
    m_view->setColumnWidth(0, 60);
    m_view->setColumnWidth(1, 190);
    m_view->setColumnWidth(2, 110);

    m_count->setText(QStringLiteral("共 %1 条操作记录").arg(m_model->rowCount()));
    emit statusMessage(QStringLiteral("操作记录已刷新"));
}
