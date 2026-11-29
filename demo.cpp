#include "demo.h"

#include "mainwindow.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDebug>
#include <QDateEdit>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>
#include <QTimer>
#include <QWidget>

DemoRunner::DemoRunner(MainWindow *window, const QString &outDir, bool slow)
    : QObject(window)
    , m_win(window)
    , m_dir(outDir)
    , m_slow(slow)
{
}

void DemoRunner::start()
{
    QDir().mkpath(m_dir);
    QTimer::singleShot(500, this, &DemoRunner::run);
}

void DemoRunner::wait(int ms)
{
    if (m_slow)
        ms = int(ms * 3.2);        // 录视频时放慢，方便看清每一步
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

void DemoRunner::shoot(QWidget *widget, const QString &name)
{
    if (!widget)
        return;
    wait(150);
    widget->grab().save(QString("%1/%2.png").arg(m_dir, name));
}

void DemoRunner::run()
{
    auto page = [this](const char *name) { return m_win->findChild<QWidget *>(name); };
    auto act  = [&page](const char *pageName, const char *actName) {
        QWidget *p = page(pageName);
        return p ? p->findChild<QAction *>(actName) : nullptr;
    };

    QWidget *login = page("pageLogin");
    QWidget *welcome = page("pageWelcome");
    QWidget *patient = page("pagePatient");
    QWidget *history = page("pageHistory");

    // 1. 登录页
    wait(900);          // 让登录界面先停留一会儿，录视频时看得清
    shoot(m_win, "10_login");

    auto *editUser = login->findChild<QLineEdit *>("editUser");
    auto *editPwd  = login->findChild<QLineEdit *>("editPwd");
    auto *btnLogin = login->findChild<QPushButton *>("btnLogin");

    // 2. 错误密码（异常场景一）
    editUser->setText("admin");
    editPwd->setText("000000");
    btnLogin->click();
    wait(300);
    shoot(m_win, "31_login_wrong");

    // 3. 正确登录
    editPwd->setText("123456");
    btnLogin->click();
    wait(500);
    shoot(m_win, "11_welcome");

    // 4. 进入患者管理
    welcome->findChild<QPushButton *>("btnEntryPatient")->click();
    wait(400);
    shoot(m_win, "12_patient_list");

    // 5. 查询命中
    auto *search = patient->findChild<QLineEdit *>("searchEdit");
    search->setText(QStringLiteral("陈"));
    act("pagePatient", "actPatientSearch")->trigger();
    wait(300);
    shoot(m_win, "13_patient_search");

    // 6. 查询无结果（异常场景二）
    search->setText("zzz");
    act("pagePatient", "actPatientSearch")->trigger();
    wait(300);
    shoot(m_win, "14_patient_search_none");

    // 7. 恢复全部
    act("pagePatient", "actPatientReset")->trigger();
    wait(300);

    qDebug() << "[demo] step 8 add";
    // 8. 新增患者：先挂一个定时器抓对话框，再触发动作（动作会阻塞在 exec）
    QTimer::singleShot(400, this, [this] {
        auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        qDebug() << "[demo] modal widget" << dlg;
        if (!dlg)
            return;
        shoot(dlg, "15_patient_add_dialog");

        // 先演示必填校验：姓名身份证都空着直接点保存，应弹提示而不是写库
        QTimer::singleShot(300, this, [this] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            shoot(box, "32_add_validate");
            if (auto *btn = box->buttons().value(0))
                btn->click();
        });
        dlg->findChild<QPushButton *>("btnPatientSave")->click();

        dlg->findChild<QLineEdit *>("editName")->setText(QStringLiteral("郑一鸣"));
        dlg->findChild<QLineEdit *>("editIdCard")->setText("441900199912121234");
        dlg->findChild<QLineEdit *>("editPhone")->setText("13900139000");
        dlg->findChild<QComboBox *>("comboSex")->setCurrentIndex(0);
        dlg->findChild<QDateEdit *>("dateDob")->setDate(QDate(1999, 12, 12));
        dlg->findChild<QDoubleSpinBox *>("spinHeight")->setValue(176.0);
        dlg->findChild<QDoubleSpinBox *>("spinWeight")->setValue(70.5);
        wait(700);                       // 留一点时间让画面停在填好的表单上
        dlg->findChild<QPushButton *>("btnPatientSave")->click();
    });
    qDebug() << "[demo] trigger add";
    act("pagePatient", "actPatientAdd")->trigger();
    qDebug() << "[demo] add returned";
    wait(500);
    shoot(m_win, "16_patient_added");

    // 9. 修改刚新增的记录
    QTimer::singleShot(400, this, [this] {
        auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dlg)
            return;
        shoot(dlg, "17_patient_edit_dialog");
        dlg->findChild<QDoubleSpinBox *>("spinWeight")->setValue(72.5);
        dlg->findChild<QLineEdit *>("editPhone")->setText("13900139001");
        wait(700);
        dlg->findChild<QPushButton *>("btnPatientSave")->click();
    });
    act("pagePatient", "actPatientEdit")->trigger();
    wait(500);
    shoot(m_win, "18_patient_edited");

    // 10. 删除确认（异常场景三：删除需二次确认）
    QTimer::singleShot(400, this, [this] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box)
            return;
        shoot(box, "19_patient_delete_confirm");
        for (QAbstractButton *b : box->buttons()) {
            if (box->buttonRole(b) == QMessageBox::AcceptRole) {
                b->click();
                break;
            }
        }
    });
    act("pagePatient", "actPatientDelete")->trigger();
    wait(500);
    shoot(m_win, "20_patient_deleted");

    // 11. 医生管理
    m_win->findChild<QAction *>("actBack")->trigger();
    wait(300);
    welcome->findChild<QPushButton *>("btnEntryDoctor")->click();
    wait(400);
    shoot(m_win, "21_doctor");

    // 12. 科室管理
    m_win->findChild<QAction *>("actBack")->trigger();
    wait(300);
    welcome->findChild<QPushButton *>("btnEntryDept")->click();
    wait(400);
    shoot(m_win, "22_department");

    // 13. 操作记录
    m_win->findChild<QAction *>("actBack")->trigger();
    wait(300);
    welcome->findChild<QPushButton *>("btnEntryHistory")->click();
    wait(400);
    shoot(m_win, "23_history");

    // 14. 退出登录（需要确认）
    QTimer::singleShot(400, this, [this] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box)
            return;
        shoot(box, "24_logout_confirm");
        for (QAbstractButton *b : box->buttons()) {
            if (box->buttonRole(b) == QMessageBox::YesRole) {
                b->click();
                break;
            }
        }
    });
    m_win->findChild<QAction *>("actLogout")->trigger();
    wait(600);
    shoot(m_win, "25_logged_out");

    qApp->quit();
}
