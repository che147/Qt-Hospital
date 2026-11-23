#include "patientdialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlField>
#include <QSqlQuery>
#include <QSpinBox>
#include <QVBoxLayout>

PatientDialog::PatientDialog(Mode mode, const QSqlRecord &record, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setWindowTitle(mode == AddMode ? QStringLiteral("新增患者信息")
                                   : QStringLiteral("编辑患者信息"));
    setModal(true);
    setMinimumWidth(520);

    m_id = new QLineEdit(this);
    m_id->setObjectName("editId");
    m_id->setReadOnly(true);              // 主键由程序生成，不允许手工改
    m_id->setText(record.value("ID").toString());

    m_name = new QLineEdit(this);
    m_name->setObjectName("editName");
    m_name->setMaxLength(50);
    m_name->setText(record.value("NAME").toString());

    m_idCard = new QLineEdit(this);
    m_idCard->setObjectName("editIdCard");
    m_idCard->setMaxLength(18);
    m_idCard->setPlaceholderText(QStringLiteral("18 位身份证号"));
    m_idCard->setText(record.value("ID_CARD").toString());

    m_sex = new QComboBox(this);
    m_sex->setObjectName("comboSex");
    m_sex->addItem(QStringLiteral("男"), 1);
    m_sex->addItem(QStringLiteral("女"), 0);
    m_sex->setCurrentIndex(record.value("SEX").toInt() == 0 ? 1 : 0);

    m_dob = new QDateEdit(this);
    m_dob->setObjectName("dateDob");
    m_dob->setCalendarPopup(true);
    m_dob->setDisplayFormat("yyyy-MM-dd");
    QDate dob = QDate::fromString(record.value("DOB").toString(), "yyyy-MM-dd");
    m_dob->setDate(dob.isValid() ? dob : QDate(2000, 1, 1));

    m_height = new QDoubleSpinBox(this);
    m_height->setObjectName("spinHeight");
    m_height->setRange(0, 250);
    m_height->setDecimals(1);
    m_height->setSuffix(QStringLiteral(" cm"));
    m_height->setValue(record.value("HEIGHT").toDouble());

    m_weight = new QDoubleSpinBox(this);
    m_weight->setObjectName("spinWeight");
    m_weight->setRange(0, 300);
    m_weight->setDecimals(1);
    m_weight->setSuffix(QStringLiteral(" kg"));
    m_weight->setValue(record.value("WEIGHT").toDouble());

    m_phone = new QLineEdit(this);
    m_phone->setObjectName("editPhone");
    m_phone->setMaxLength(11);
    m_phone->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_phone->setText(record.value("MOBILEPHONE").toString());

    m_age = new QSpinBox(this);
    m_age->setObjectName("spinAge");
    m_age->setRange(0, 130);
    m_age->setSuffix(QStringLiteral(" 岁"));
    m_age->setValue(record.value("AGE").toInt());

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(12);
    form->addRow(QStringLiteral("ID："), m_id);
    form->addRow(QStringLiteral("姓名："), m_name);
    form->addRow(QStringLiteral("身份证："), m_idCard);
    form->addRow(QStringLiteral("性别："), m_sex);
    form->addRow(QStringLiteral("出生日期："), m_dob);
    form->addRow(QStringLiteral("身高："), m_height);
    form->addRow(QStringLiteral("体重："), m_weight);
    form->addRow(QStringLiteral("手机号："), m_phone);
    form->addRow(QStringLiteral("年龄："), m_age);

    auto *buttons = new QDialogButtonBox(this);
    QPushButton *btnSave = buttons->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
    btnSave->setObjectName("btnPatientSave");
    btnSave->setProperty("role", "primary");
    QPushButton *btnCancel = buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    // 注意：自定义文字的按钮不能用 button(QDialogButtonBox::Cancel) 取，
    // 那里只有标准按钮才取得到，直接解引用会拿到空指针
    btnCancel->setProperty("role", "ghost");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(18);
    root->addLayout(form);
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &PatientDialog::onSave);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // 选完出生日期自动算年龄，减少手工填错
    connect(m_dob, &QDateEdit::dateChanged, this, [this](const QDate &d) {
        const QDate today = QDate::currentDate();
        int years = today.year() - d.year();
        if (today.month() < d.month() || (today.month() == d.month() && today.day() < d.day()))
            --years;
        m_age->setValue(qMax(0, years));
    });
}

QString PatientDialog::patientId() const
{
    return m_id->text();
}

QSqlRecord PatientDialog::patientRecord() const
{
    QSqlRecord rec;
    auto add = [&rec](const QString &name, const QVariant &value) {
        rec.append(QSqlField(name, value.metaType()));
        rec.setValue(name, value);
    };
    add("ID", m_id->text());
    add("ID_CARD", m_idCard->text().trimmed());
    add("NAME", m_name->text().trimmed());
    add("SEX", m_sex->currentData().toInt());
    add("DOB", m_dob->date().toString("yyyy-MM-dd"));
    add("HEIGHT", m_height->value());
    add("WEIGHT", m_weight->value());
    add("MOBILEPHONE", m_phone->text().trimmed());
    add("AGE", m_age->value());
    add("CREATEDTIMESTAMP", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    return rec;
}

bool PatientDialog::idCardExists(const QString &idCard) const
{
    QSqlQuery q(QSqlDatabase::database("hospital_conn"));
    q.prepare("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?");
    q.addBindValue(idCard);
    q.addBindValue(m_id->text());
    if (q.exec() && q.next())
        return q.value(0).toInt() > 0;
    return false;
}

bool PatientDialog::validateInputs()
{
    const QString name = m_name->text().trimmed();
    const QString idCard = m_idCard->text().trimmed();
    const QString phone = m_phone->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验未通过"),
                             QStringLiteral("姓名不能为空。"));
        m_name->setFocus();
        return false;
    }
    if (idCard.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验未通过"),
                             QStringLiteral("身份证号不能为空。"));
        m_idCard->setFocus();
        return false;
    }
    static const QRegularExpression idPattern("^\\d{17}[\\dXx]$");
    if (!idPattern.match(idCard).hasMatch()) {
        QMessageBox::warning(this, QStringLiteral("校验未通过"),
                             QStringLiteral("身份证号格式不正确，应为 18 位（末位可为 X）。"));
        m_idCard->setFocus();
        return false;
    }
    if (idCardExists(idCard)) {
        QMessageBox::warning(this, QStringLiteral("校验未通过"),
                             QStringLiteral("该身份证号已存在，不能重复登记。"));
        m_idCard->setFocus();
        return false;
    }
    if (!phone.isEmpty()) {
        static const QRegularExpression phonePattern("^1\\d{10}$");
        if (!phonePattern.match(phone).hasMatch()) {
            QMessageBox::warning(this, QStringLiteral("校验未通过"),
                                 QStringLiteral("手机号应为 11 位数字且以 1 开头，或留空。"));
            m_phone->setFocus();
            return false;
        }
    }
    return true;
}

void PatientDialog::onSave()
{
    if (!validateInputs())
        return;
    accept();
}
