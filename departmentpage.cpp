#include "departmentpage.h"

#include "dbmanager.h"

#include <QAction>
#include <QDateTime>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(QWidget *parent)
    : QWidget(parent)
{
    m_model = new QSqlTableModel(this, QSqlDatabase::database("hospital_conn"));
    m_model->setTable("Department");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->select();
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));

    m_view = new QTableView(this);
    m_view->setObjectName("tableDepartments");
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setColumnWidth(0, 160);

    auto *toolbar = new QToolBar(this);
    toolbar->setObjectName("pageToolBar");
    toolbar->setMovable(false);
    QAction *actAdd    = toolbar->addAction(QStringLiteral("添加"));
    actAdd->setObjectName("actDeptAdd");
    QAction *actDelete = toolbar->addAction(QStringLiteral("删除"));
    actDelete->setObjectName("actDeptDelete");
    toolbar->addSeparator();
    QAction *actSave   = toolbar->addAction(QStringLiteral("保存"));
    actSave->setObjectName("actDeptSave");

    m_count = new QLabel(this);
    m_count->setObjectName("countLabel");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);
    root->addWidget(toolbar);
    root->addWidget(m_view, 1);
    root->addWidget(m_count);

    connect(actAdd,    &QAction::triggered, this, &DepartmentPage::onAdd);
    connect(actDelete, &QAction::triggered, this, &DepartmentPage::onDelete);
    connect(actSave,   &QAction::triggered, this, &DepartmentPage::onSave);

    updateCountLabel();
}

void DepartmentPage::refresh()
{
    m_model->select();
    updateCountLabel();
}

void DepartmentPage::updateCountLabel()
{
    m_count->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
}

void DepartmentPage::onAdd()
{
    const int row = m_model->rowCount();
    if (!m_model->insertRow(row)) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), m_model->lastError().text());
        return;
    }
    const QString seq = QDateTime::currentDateTime().toString("HHmmss");
    m_model->setData(m_model->index(row, 0), "D" + seq);
    m_model->setData(m_model->index(row, 1), QStringLiteral("新科室"));
    m_view->selectRow(row);
    m_view->scrollToBottom();
    emit statusMessage(QStringLiteral("已插入一行，修改编号和名称后点“保存”"));
}

void DepartmentPage::onDelete()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选择要删除的科室。"));
        return;
    }
    const QString name = m_model->record(idx.row()).value("NAME").toString();

    QMessageBox box(QMessageBox::Question, QStringLiteral("删除确认"),
                    QStringLiteral("确定删除科室“%1”吗？\n若该科室下还有医生，数据库会拒绝删除。")
                        .arg(name),
                    QMessageBox::NoButton, this);
    QPushButton *yes = box.addButton(QStringLiteral("确定删除"), QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != yes)
        return;

    if (!m_model->removeRow(idx.row())) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), m_model->lastError().text());
        return;
    }
    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        m_model->select();
        QMessageBox::warning(this, QStringLiteral("删除失败"),
                             QStringLiteral("该科室可能仍被医生信息引用，请先调整医生所属科室。\n\n%1")
                                 .arg(err));
        return;
    }
    m_model->select();
    updateCountLabel();
    DBManager::instance().logEvent(QStringLiteral("删除科室：%1").arg(name));
    emit statusMessage(QStringLiteral("已删除科室 %1").arg(name));
}

void DepartmentPage::onSave()
{
    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("请检查科室编号是否重复、名称是否为空。\n\n%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    m_model->select();
    updateCountLabel();
    DBManager::instance().logEvent(QStringLiteral("保存科室信息变更"));
    emit statusMessage(QStringLiteral("科室信息已保存"));
}
