#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QSpinBox;

/**
 * 新增 / 修改患者信息的表单对话框。
 * 保存前统一做必填与格式校验，校验通过才 accept()，由调用方写库。
 */
class PatientDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { AddMode, EditMode };

    explicit PatientDialog(Mode mode, const QSqlRecord &record, QWidget *parent = nullptr);

    QSqlRecord patientRecord() const;
    QString patientId() const;

private slots:
    void onSave();

private:
    bool validateInputs();
    bool idCardExists(const QString &idCard) const;

    Mode m_mode;
    QLineEdit *m_id = nullptr;
    QLineEdit *m_name = nullptr;
    QLineEdit *m_idCard = nullptr;
    QComboBox *m_sex = nullptr;
    QDateEdit *m_dob = nullptr;
    QDoubleSpinBox *m_height = nullptr;
    QDoubleSpinBox *m_weight = nullptr;
    QLineEdit *m_phone = nullptr;
    QSpinBox *m_age = nullptr;
};

#endif // PATIENTDIALOG_H
