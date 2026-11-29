#ifndef DEMO_H
#define DEMO_H

#include <QObject>
#include <QString>

#include <functional>

class MainWindow;
class QWidget;
class QLineEdit;
class QDialog;

/**
 * 一键演示 / 自动截图。
 * 用 main.exe --demo 输出目录 [--slow] 启动后，程序会自己走一遍登录、查询、增删改、
 * 医生/科室/操作记录等流程，并把每一步的界面存成 PNG。
 *
 * 演示时会把系统鼠标移到目标控件上再“按下”，输入框按字符逐个敲入，
 * 这样录出来的视频看起来是正常人在操作，而不是瞬间粘贴。
 * 仅用于实验报告取材、录屏和自测，正常启动不会执行。
 */
class DemoRunner : public QObject
{
    Q_OBJECT
public:
    DemoRunner(MainWindow *window, const QString &outDir, bool slow = false);
    void start();

private:
    void run();
    void wait(int ms);
    void shoot(QWidget *widget, const QString &name);

    // 下面几个用来模拟真人操作：移鼠标、点击、逐字输入
    void moveTo(QWidget *target, int stepMs = 14);
    void click(QWidget *target);
    void typeText(QLineEdit *edit, const QString &text);
    QWidget *actionWidget(const QString &pageName, const QString &actionName);
    void clickAction(const QString &pageName, const QString &actionName);

    /** 点下去之后等弹出的模态窗口（对话框/消息框），出现后再由 handler 处理 */
    void clickAndHandleModal(QWidget *target, const std::function<void(QDialog *)> &handler,
                             int timeoutMs = 6000);

    MainWindow *m_win = nullptr;
    QString m_dir;
    bool m_slow = false;
};

#endif // DEMO_H
