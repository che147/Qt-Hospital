#include "dbmanager.h"
#include "demo.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QLibraryInfo>
#include <QFont>
#include <QMessageBox>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("医院诊疗系统"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    app.setFont(font);

    // 加载 Qt 自带的中文翻译，让标准对话框按钮显示“确定/取消”
    QTranslator qtTranslator;
    const QStringList trDirs{QLibraryInfo::path(QLibraryInfo::TranslationsPath),
                             QCoreApplication::applicationDirPath() + "/translations"};
    for (const QString &dir : trDirs) {
        if (qtTranslator.load(QStringLiteral("qt_zh_CN"), dir))
            break;
    }
    app.installTranslator(&qtTranslator);

    // 数据库连不上就直接提示并退出，避免后续每个页面都弹一次错误
    if (!DBManager::instance().open()) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"),
                              DBManager::instance().lastError());
        return 1;
    }

    MainWindow w;
    w.show();

    // 隐藏的演示模式：HospitalApp.exe --demo <输出目录>
    // 自动走一遍完整流程并截图，用于实验报告取材与回归自测
    const QStringList args = app.arguments();
    const int demoIndex = args.indexOf("--demo");
    if (demoIndex >= 0) {
        // 演示模式下把日志写到文件，方便排查自动化流程中断的位置
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext &, const QString &msg) {
            QFile log(QStringLiteral("demo_log.txt"));
            if (log.open(QIODevice::Append))
                log.write(msg.toUtf8() + "\n");
        });
        const QString dir = (demoIndex + 1 < args.size()) ? args.at(demoIndex + 1)
                                                          : QStringLiteral("shots");
        const bool slow = args.contains("--slow");
        auto *runner = new DemoRunner(&w, dir, slow);
        runner->start();
    }

    return app.exec();
}
