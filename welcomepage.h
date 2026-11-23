#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

class QLabel;

/** 欢迎页：三个业务入口按钮 + 开发者信息 */
class WelcomePage : public QWidget
{
    Q_OBJECT
public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setUser(const QString &fullName);

signals:
    void openDepartment();
    void openDoctor();
    void openPatient();
    void openHistory();

private:
    QLabel *m_userLabel = nullptr;
};

#endif // WELCOMEPAGE_H
