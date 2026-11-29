#ifndef DEMO_H
#define DEMO_H

#include <QObject>
#include <QString>

class MainWindow;
class QWidget;

/**
 * 一键演示 / 自动截图。
 * 用 main.exe --demo 输出目录 启动后，程序会自己走一遍登录、查询、增删改、
 * 医生/科室/操作记录等流程，并把每一步的界面存成 PNG。
 * 仅用于实验报告收集截图和自测，正常启动不会执行。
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

    MainWindow *m_win = nullptr;
    QString m_dir;
    bool m_slow = false;
};

#endif // DEMO_H
