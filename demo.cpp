#include "demo.h"

#include "mainwindow.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCursor>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <memory>
#include <QEventLoop>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>
#include <QTimer>
#include <QToolBar>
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

namespace {
// 不随 --slow 放大的等待：鼠标移动、按钮按下这些保持正常手速
void rawPause(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}
} // namespace

void DemoRunner::wait(int ms)
{
    if (m_slow)
        ms = int(ms * 3.0);        // 录视频时放慢，方便看清每一步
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

// ---------------------------------------------------------------- 模拟真人操作
void DemoRunner::moveTo(QWidget *target, int stepMs)
{
    if (!target)
        return;
    const QPoint end = target->mapToGlobal(target->rect().center());
    const QPoint start = QCursor::pos();
    if ((end - start).manhattanLength() < 4) {
        QCursor::setPos(end);
        return;
    }
    const int steps = 14;
    for (int i = 1; i <= steps; ++i) {
        const qreal t = qreal(i) / steps;
        const qreal e = 1.0 - (1.0 - t) * (1.0 - t);      // 先快后慢，像手移过去
        QCursor::setPos(QPoint(qRound(start.x() + (end.x() - start.x()) * e),
                               qRound(start.y() + (end.y() - start.y()) * e)));
        rawPause(stepMs);                                  // 约 0.2 秒到位
    }
}

void DemoRunner::click(QWidget *target)
{
    if (!target)
        return;
    moveTo(target);
    rawPause(120);
    if (auto *btn = qobject_cast<QAbstractButton *>(target)) {
        btn->animateClick();            // 有按下再弹起的动画，看起来就是点了一下
        rawPause(320);
    } else {
        target->setFocus(Qt::MouseFocusReason);
        rawPause(150);
    }
}

void DemoRunner::typeText(QLineEdit *edit, const QString &text)
{
    if (!edit)
        return;
    moveTo(edit);
    wait(180);
    edit->setFocus(Qt::MouseFocusReason);
    edit->selectAll();
    wait(120);
    edit->clear();
    wait(100);

    // 一个字符一个字符敲进去，间隔接近正常人打字
    const int perChar = m_slow ? 210 : 90;
    for (const QChar &ch : text) {
        edit->insert(QString(ch));
        QEventLoop loop;
        QTimer::singleShot(perChar, &loop, &QEventLoop::quit);
        loop.exec();
    }
    wait(180);
}

QWidget *DemoRunner::actionWidget(const QString &pageName, const QString &actionName)
{
    QWidget *host = pageName.isEmpty() ? m_win : m_win->findChild<QWidget *>(pageName);
    if (!host)
        return nullptr;
    QAction *action = host->findChild<QAction *>(actionName);
    if (!action && host != m_win)
        action = m_win->findChild<QAction *>(actionName);
    if (!action)
        return nullptr;
    for (QToolBar *bar : m_win->findChildren<QToolBar *>()) {
        if (QWidget *w = bar->widgetForAction(action))
            return w;
    }
    return nullptr;
}

void DemoRunner::clickAction(const QString &pageName, const QString &actionName)
{
    if (QWidget *w = actionWidget(pageName, actionName)) {
        click(w);
        return;
    }
    QWidget *host = pageName.isEmpty() ? m_win : m_win->findChild<QWidget *>(pageName);
    if (host)
        if (QAction *a = host->findChild<QAction *>(actionName))
            a->trigger();
}

void DemoRunner::clickAndHandleModal(QWidget *target,
                                     const std::function<void(QDialog *)> &handler,
                                     int timeoutMs)
{
    if (!target)
        return;

    // 点下去之后可能同步弹出模态窗口，点这一下会阻塞到窗口关闭，
    // 所以用轮询定时器在嵌套事件循环里等它出现，出现后交给 handler 处理。
    // handled 标记很关键：窗口关掉之后可能还有一次已排队的 timeout，
    // 没有标记就会重复处理，甚至对已经销毁的控件动手。
    struct State {
        QTimer *timer = nullptr;
        QElapsedTimer clock;
        bool handled = false;
    };
    auto st = std::make_shared<State>();
    st->clock.start();

    auto *timer = new QTimer(this);
    st->timer = timer;
    timer->setInterval(120);

    connect(timer, &QTimer::timeout, this, [this, st, handler, timeoutMs] {
        if (st->handled)
            return;

        if (auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            st->handled = true;
            st->timer->stop();
            st->timer->deleteLater();
            handler(dlg);
            return;
        }
        if (st->clock.elapsed() > timeoutMs) {
            st->handled = true;
            st->timer->stop();
            st->timer->deleteLater();
            // 兜底：真等不到就把模态窗口关掉，宁可跳过这一步也不让演示卡死
            if (auto *stuck = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                stuck->close();
        }
    });

    timer->start();
    click(target);

    if (!st->handled) {
        st->handled = true;
        timer->stop();
        timer->deleteLater();
    }
}

void DemoRunner::run()
{
    auto page = [this](const char *name) { return m_win->findChild<QWidget *>(name); };

    QWidget *login = page("pageLogin");
    QWidget *welcome = page("pageWelcome");
    QWidget *patient = page("pagePatient");

    // 1. 登录页
    wait(600);
    shoot(m_win, "10_login");

    auto *editUser = login->findChild<QLineEdit *>("editUser");
    auto *editPwd  = login->findChild<QLineEdit *>("editPwd");
    auto *btnLogin = login->findChild<QPushButton *>("btnLogin");

    // 2. 错误密码（异常场景一）：先敲用户名，再敲 6 位错误密码
    typeText(editUser, "admin");
    typeText(editPwd, "000000");
    click(btnLogin);
    shoot(m_win, "31_login_wrong");

    // 3. 改成正确密码重新登录
    typeText(editPwd, "123456");
    click(btnLogin);
    wait(400);
    shoot(m_win, "11_welcome");

    // 4. 进入患者管理
    click(welcome->findChild<QPushButton *>("btnEntryPatient"));
    wait(300);
    shoot(m_win, "12_patient_list");

    // 5. 查询命中：在搜索框里打“陈”
    auto *search = patient->findChild<QLineEdit *>("searchEdit");
    typeText(search, QStringLiteral("陈"));
    clickAction("pagePatient", "actPatientSearch");
    shoot(m_win, "13_patient_search");

    // 6. 查询无结果（异常场景二）
    typeText(search, "zzz");
    clickAction("pagePatient", "actPatientSearch");
    shoot(m_win, "14_patient_search_none");

    // 7. 恢复全部
    clickAction("pagePatient", "actPatientReset");
    wait(250);

    // 8. 新增患者
    clickAndHandleModal(actionWidget("pagePatient", "actPatientAdd"), [this](QDialog *dlg) {
        shoot(dlg, "15_patient_add_dialog");
        auto *save = dlg->findChild<QPushButton *>("btnPatientSave");

        // 先什么都不填直接保存，抓必填校验的提示
        clickAndHandleModal(save, [this](QDialog *box) {
            shoot(box, "32_add_validate");
            if (auto *msg = qobject_cast<QMessageBox *>(box))
                if (auto *b = msg->buttons().value(0))
                    click(b);
        });

        typeText(dlg->findChild<QLineEdit *>("editName"), QStringLiteral("郑一鸣"));
        typeText(dlg->findChild<QLineEdit *>("editIdCard"), "441900199912121234");
        typeText(dlg->findChild<QLineEdit *>("editPhone"), "13900139000");

        auto *sex = dlg->findChild<QComboBox *>("comboSex");
        click(sex);
        sex->setCurrentIndex(0);
        wait(250);

        auto *dob = dlg->findChild<QDateEdit *>("dateDob");
        click(dob);
        dob->setDate(QDate(1999, 12, 12));
        wait(250);

        auto *height = dlg->findChild<QDoubleSpinBox *>("spinHeight");
        click(height);
        height->setValue(176.0);
        wait(250);

        auto *weight = dlg->findChild<QDoubleSpinBox *>("spinWeight");
        click(weight);
        weight->setValue(70.5);
        wait(500);

        click(save);
    });
    wait(400);
    shoot(m_win, "16_patient_added");

    // 9. 修改刚新增的记录
    clickAndHandleModal(actionWidget("pagePatient", "actPatientEdit"), [this](QDialog *dlg) {
        shoot(dlg, "17_patient_edit_dialog");

        auto *weight = dlg->findChild<QDoubleSpinBox *>("spinWeight");
        click(weight);
        weight->setValue(72.5);
        wait(300);

        typeText(dlg->findChild<QLineEdit *>("editPhone"), "13900139001");
        wait(300);
        click(dlg->findChild<QPushButton *>("btnPatientSave"));
    });
    wait(400);
    shoot(m_win, "18_patient_edited");

    // 10. 删除确认（异常场景三：删除需二次确认）
    clickAndHandleModal(actionWidget("pagePatient", "actPatientDelete"), [this](QDialog *box) {
        shoot(box, "19_patient_delete_confirm");
        if (auto *msg = qobject_cast<QMessageBox *>(box)) {
            for (QAbstractButton *b : msg->buttons()) {
                if (msg->buttonRole(b) == QMessageBox::AcceptRole) {
                    click(b);
                    break;
                }
            }
        }
    });
    wait(400);
    shoot(m_win, "20_patient_deleted");

    // 11. 医生管理
    clickAction(QString(), "actBack");
    wait(250);
    click(welcome->findChild<QPushButton *>("btnEntryDoctor"));
    wait(300);
    shoot(m_win, "21_doctor");

    // 12. 科室管理
    clickAction(QString(), "actBack");
    wait(250);
    click(welcome->findChild<QPushButton *>("btnEntryDept"));
    wait(300);
    shoot(m_win, "22_department");

    // 13. 操作记录
    clickAction(QString(), "actBack");
    wait(250);
    click(welcome->findChild<QPushButton *>("btnEntryHistory"));
    wait(300);
    shoot(m_win, "23_history");

    // 14. 退出登录（需要确认）
    clickAndHandleModal(actionWidget(QString(), "actLogout"), [this](QDialog *box) {
        shoot(box, "24_logout_confirm");
        if (auto *msg = qobject_cast<QMessageBox *>(box)) {
            for (QAbstractButton *b : msg->buttons()) {
                if (msg->buttonRole(b) == QMessageBox::YesRole) {
                    click(b);
                    break;
                }
            }
        }
    });
    wait(500);
    shoot(m_win, "25_logged_out");

    qApp->quit();
}
