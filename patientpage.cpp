#include "patientpage.h"

#include "dbmanager.h"
#include "delegates.h"
#include "patientdialog.h"

#include <QAction>
#include <QDate>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlField>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
{
    setupModel();
    setupView();

    // 工具栏采用代码方式构建：搜索框是 QLineEdit，用 addWidget 直接塞进工具栏
    m_toolbar = new QToolBar(this);
    m_toolbar->setObjectName("pageToolBar");
    m_toolbar->setMovable(false);
    m_toolbar->setIconSize(QSize(18, 18));

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("按姓名 / 身份证 / 手机号查询"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedWidth(260);
    m_search->setObjectName("searchEdit");

    QAction *actSearch = m_toolbar->addAction(QStringLiteral("查找"));
    actSearch->setObjectName("actPatientSearch");
    actSearch->setShortcut(QKeySequence::Find);                 // Ctrl+F
    m_toolbar->addWidget(m_search);
    QAction *actReset = m_toolbar->addAction(QStringLiteral("显示全部"));
    actReset->setObjectName("actPatientReset");
    actReset->setShortcut(QKeySequence(Qt::Key_F5));
    m_toolbar->addSeparator();
    QAction *actAdd = m_toolbar->addAction(QStringLiteral("添加"));
    actAdd->setObjectName("actPatientAdd");
    actAdd->setShortcut(QKeySequence::New);                     // Ctrl+N
    QAction *actEdit = m_toolbar->addAction(QStringLiteral("修改"));
    actEdit->setObjectName("actPatientEdit");
    actEdit->setShortcut(QKeySequence(Qt::Key_F2));
    QAction *actDelete = m_toolbar->addAction(QStringLiteral("删除"));
    actDelete->setObjectName("actPatientDelete");
    actDelete->setShortcut(QKeySequence::Delete);               // Del

    m_count = new QLabel(this);
    m_count->setObjectName("countLabel");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);
    root->addWidget(m_toolbar);
    root->addWidget(m_view, 1);
    root->addWidget(m_count);

    connect(actSearch, &QAction::triggered, this, &PatientPage::onSearch);
    connect(m_search, &QLineEdit::returnPressed, this, &PatientPage::onSearch);
    connect(actReset, &QAction::triggered, this, &PatientPage::onResetSearch);
    connect(actAdd, &QAction::triggered, this, &PatientPage::onAdd);
    connect(actEdit, &QAction::triggered, this, &PatientPage::onEdit);
    connect(actDelete, &QAction::triggered, this, &PatientPage::onDelete);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &PatientPage::onSelectionChanged);
    connect(m_view, &QTableView::doubleClicked, this, &PatientPage::onEdit);
}

void PatientPage::setupModel()
{
    m_model = new QSqlTableModel(this, QSqlDatabase::database("hospital_conn"));
    m_model->setTable("Patient");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(0, Qt::AscendingOrder);

    static const char *headers[] = {"ID", "身份证", "姓名", "性别", "出生日期",
                                    "身高(cm)", "体重(kg)", "手机号", "年龄", "建档时间"};
    m_model->select();
    for (int i = 0; i < m_model->columnCount() && i < 10; ++i)
        m_model->setHeaderData(i, Qt::Horizontal, QString::fromUtf8(headers[i]));
}

void PatientPage::setupView()
{
    m_view = new QTableView(this);
    m_view->setObjectName("tablePatients");
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(false);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->setColumnWidth(0, 150);
    m_view->setColumnWidth(1, 168);
    m_view->setColumnWidth(2, 90);
    m_view->setColumnWidth(3, 60);
    m_view->setColumnWidth(4, 100);
    m_view->setColumnWidth(5, 80);
    m_view->setColumnWidth(6, 80);
    m_view->setColumnWidth(7, 110);
    m_view->setColumnWidth(8, 60);
    m_view->setItemDelegateForColumn(3, new SexDelegate(this));
    m_view->setItemDelegateForColumn(4, new DateDelegate(this));
}

void PatientPage::refresh()
{
    m_search->clear();
    m_model->setFilter(QString());
    m_model->select();
    updateCountLabel();
    m_view->clearSelection();
}

void PatientPage::focusSearch()
{
    m_search->setFocus();
    m_search->selectAll();
}

void PatientPage::updateCountLabel()
{
    m_count->setText(QStringLiteral("共 %1 条患者记录").arg(m_model->rowCount()));
}

int PatientPage::currentRow() const
{
    const QModelIndex idx = m_view->currentIndex();
    return idx.isValid() ? idx.row() : -1;
}

QString PatientPage::generateId() const
{
    // 主键由程序生成：P + 时间戳，避免手填主键重复
    QString base = "P" + QDateTime::currentDateTime().toString("yyyyMMddHHmmss");
    QString id = base;
    int seq = 1;
    QSqlQuery q(QSqlDatabase::database("hospital_conn"));
    while (true) {
        q.prepare("SELECT COUNT(*) FROM Patient WHERE ID = ?");
        q.addBindValue(id);
        if (q.exec() && q.next() && q.value(0).toInt() == 0)
            break;
        id = base + QString("-%1").arg(seq++);
    }
    return id;
}

void PatientPage::selectById(const QString &id)
{
    for (int r = 0; r < m_model->rowCount(); ++r) {
        if (m_model->record(r).value("ID").toString() == id) {
            m_view->selectRow(r);
            m_view->scrollTo(m_model->index(r, 0));
            return;
        }
    }
}

void PatientPage::onSearch()
{
    const QString kw = m_search->text().trimmed();
    if (kw.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        QString safe = kw;
        safe.replace("'", "''");          // 单引号转义，避免拼接 SQL 出错
        m_model->setFilter(QString("NAME LIKE '%%1%' OR ID_CARD LIKE '%%1%' "
                                   "OR MOBILEPHONE LIKE '%%1%'").arg(safe));
    }
    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"), m_model->lastError().text());
        return;
    }
    updateCountLabel();
    if (m_model->rowCount() == 0) {
        emit statusMessage(QStringLiteral("没有找到与“%1”匹配的患者记录，可换个关键字或点“显示全部”").arg(kw));
        m_view->clearSelection();
    } else {
        emit statusMessage(QStringLiteral("查询到 %1 条记录").arg(m_model->rowCount()));
        m_view->selectRow(0);
    }
}

void PatientPage::onResetSearch()
{
    refresh();
    emit statusMessage(QStringLiteral("已显示全部患者记录"));
}

void PatientPage::onAdd()
{
    QSqlRecord seed;
    seed.append(QSqlField("ID", QMetaType(QMetaType::QString)));
    seed.setValue("ID", generateId());
    seed.append(QSqlField("SEX", QMetaType(QMetaType::Int)));
    seed.setValue("SEX", 1);
    seed.append(QSqlField("DOB", QMetaType(QMetaType::QString)));
    seed.setValue("DOB", QDate::currentDate().addYears(-30).toString("yyyy-MM-dd"));
    seed.append(QSqlField("HEIGHT", QMetaType(QMetaType::Double)));
    seed.setValue("HEIGHT", 0.0);
    seed.append(QSqlField("WEIGHT", QMetaType(QMetaType::Double)));
    seed.setValue("WEIGHT", 0.0);
    seed.append(QSqlField("AGE", QMetaType(QMetaType::Int)));
    seed.setValue("AGE", 30);

    PatientDialog dlg(PatientDialog::AddMode, seed, this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const QSqlRecord rec = dlg.patientRecord();
    if (!m_model->insertRecord(m_model->rowCount(), rec)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), m_model->lastError().text());
        return;
    }
    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::warning(this, QStringLiteral("新增失败"), err);
        return;
    }
    m_model->select();
    updateCountLabel();
    selectById(rec.value("ID").toString());

    DBManager::instance().logEvent(
        QStringLiteral("新增患者：%1（ID %2）").arg(rec.value("NAME").toString(), rec.value("ID").toString()));
    emit statusMessage(QStringLiteral("已新增患者 %1").arg(rec.value("NAME").toString()));
}

void PatientPage::onEdit()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的患者。"));
        return;
    }

    const QSqlRecord oldRec = m_model->record(row);
    PatientDialog dlg(PatientDialog::EditMode, oldRec, this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    QSqlRecord newRec = dlg.patientRecord();
    newRec.setValue("CREATEDTIMESTAMP", oldRec.value("CREATEDTIMESTAMP"));   // 建档时间不覆盖
    if (!m_model->setRecord(row, newRec)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), m_model->lastError().text());
        return;
    }
    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::warning(this, QStringLiteral("修改失败"), err);
        return;
    }
    m_model->select();
    updateCountLabel();
    selectById(newRec.value("ID").toString());

    DBManager::instance().logEvent(
        QStringLiteral("修改患者：%1（ID %2）").arg(newRec.value("NAME").toString(), newRec.value("ID").toString()));
    emit statusMessage(QStringLiteral("已保存对患者 %1 的修改").arg(newRec.value("NAME").toString()));
}

void PatientPage::onDelete()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的患者。"));
        return;
    }

    const QSqlRecord rec = m_model->record(row);
    const QString name = rec.value("NAME").toString();
    const QString id = rec.value("ID").toString();

    QMessageBox box(QMessageBox::Question, QStringLiteral("删除确认"),
                    QStringLiteral("确定要删除患者“%1”（ID %2）吗？\n删除后不可恢复。")
                        .arg(name, id),
                    QMessageBox::NoButton, this);
    QPushButton *yes = box.addButton(QStringLiteral("确定删除"), QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != yes)
        return;

    if (!m_model->removeRow(row)) {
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

    DBManager::instance().logEvent(QStringLiteral("删除患者：%1（ID %2）").arg(name, id));
    emit statusMessage(QStringLiteral("已删除患者 %1").arg(name));
}

void PatientPage::onSelectionChanged()
{
    const int row = currentRow();
    if (row >= 0) {
        const QSqlRecord rec = m_model->record(row);
        emit statusMessage(QStringLiteral("当前选中：%1    %2    %3")
                               .arg(rec.value("NAME").toString(),
                                    rec.value("ID_CARD").toString(),
                                    rec.value("MOBILEPHONE").toString()));
    }
}
