#include "doctorpage.h"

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
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

DoctorPage::DoctorPage(QWidget *parent)
    : QWidget(parent)
{
    m_model = new QSqlRelationalTableModel(this, QSqlDatabase::database("hospital_conn"));
    m_model->setTable("Doctor");
    m_model->setEditStrategy(QSqlRelationalTableModel::OnManualSubmit);
    m_model->setRelation(4, QSqlRelation("Department", "ID", "NAME"));   // 第 4 列 = DEPARTMENT_ID
    m_model->select();

    // 列顺序：ID(0) EMPLOYEE_NO(1) NAME(2) TITLE(3) DEPARTMENT_ID(4)
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("职称"));
    m_model->setHeaderData(4, Qt::Horizontal, QStringLiteral("科室"));

    m_view = new QTableView(this);
    m_view->setObjectName("tableDoctors");
    m_view->setModel(m_model);
    m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setColumnHidden(0, true);            // 主键由程序生成，不展示
    m_view->setColumnWidth(1, 140);
    m_view->setColumnWidth(2, 140);
    m_view->setColumnWidth(3, 140);

    auto *toolbar = new QToolBar(this);
    toolbar->setObjectName("pageToolBar");
    toolbar->setMovable(false);
    QAction *actAdd    = toolbar->addAction(QStringLiteral("添加"));
    actAdd->setObjectName("actDocAdd");
    QAction *actDelete = toolbar->addAction(QStringLiteral("删除"));
    actDelete->setObjectName("actDocDelete");
    toolbar->addSeparator();
    QAction *actSave   = toolbar->addAction(QStringLiteral("保存"));
    actSave->setObjectName("actDocSave");
    QAction *actRevert = toolbar->addAction(QStringLiteral("撤销修改"));
    actRevert->setObjectName("actDocRevert");

    m_count = new QLabel(this);
    m_count->setObjectName("countLabel");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);
    root->addWidget(toolbar);
    root->addWidget(m_view, 1);
    root->addWidget(m_count);
    root->addWidget(new QLabel(QStringLiteral("提示：双击单元格可直接编辑，科室列是下拉框，"
                                              "改完点“保存”提交到数据库。"), this));

    connect(actAdd,    &QAction::triggered, this, &DoctorPage::onAdd);
    connect(actDelete, &QAction::triggered, this, &DoctorPage::onDelete);
    connect(actSave,   &QAction::triggered, this, &DoctorPage::onSave);
    connect(actRevert, &QAction::triggered, this, &DoctorPage::onRevert);

    updateCountLabel();
}

void DoctorPage::refresh()
{
    m_model->select();
    updateCountLabel();
}

void DoctorPage::updateCountLabel()
{
    m_count->setText(QStringLiteral("共 %1 名医生").arg(m_model->rowCount()));
}

void DoctorPage::onAdd()
{
    const int row = m_model->rowCount();
    if (!m_model->insertRow(row)) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), m_model->lastError().text());
        return;
    }
    // 主键与工号先给一个不重复的默认值，避免 NOT NULL / UNIQUE 冲突
    const QString seq = QDateTime::currentDateTime().toString("MMddHHmmss");
    m_model->setData(m_model->index(row, 0), "DOC" + seq);
    m_model->setData(m_model->index(row, 1), "T" + seq);
    m_model->setData(m_model->index(row, 2), QStringLiteral("新医生"));
    m_view->selectRow(row);
    m_view->scrollToBottom();
    emit statusMessage(QStringLiteral("已插入一行，请填写工号、姓名和科室后点“保存”"));
}

void DoctorPage::onDelete()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选择要删除的医生。"));
        return;
    }
    const QString name = m_model->record(idx.row()).value("NAME").toString();

    QMessageBox box(QMessageBox::Question, QStringLiteral("删除确认"),
                    QStringLiteral("确定删除医生“%1”吗？").arg(name),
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
        QMessageBox::warning(this, QStringLiteral("删除失败"), err);
        return;
    }
    m_model->select();
    updateCountLabel();
    DBManager::instance().logEvent(QStringLiteral("删除医生：%1").arg(name));
    emit statusMessage(QStringLiteral("已删除医生 %1").arg(name));
}

void DoctorPage::onSave()
{
    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("请检查工号是否重复、姓名是否为空。\n\n%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    m_model->select();
    updateCountLabel();
    DBManager::instance().logEvent(QStringLiteral("保存医生信息变更"));
    emit statusMessage(QStringLiteral("医生信息已保存"));
}

void DoctorPage::onRevert()
{
    m_model->revertAll();
    m_model->select();
    updateCountLabel();
    emit statusMessage(QStringLiteral("已撤销未保存的修改"));
}
