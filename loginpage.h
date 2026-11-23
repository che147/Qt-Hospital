#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLineEdit;
class QLabel;
class QPushButton;

/**
 * 登录页：查询 User 表校验账号密码。
 * 校验成功发出 loginSucceeded，由 MainWindow 决定跳转，页面本身不碰页面切换逻辑。
 */
class LoginPage : public QWidget
{
    Q_OBJECT
public:
    explicit LoginPage(QWidget *parent = nullptr);

    void reset();          // 退出登录后清空输入
    void focusUser();
    void setHint(const QString &text, bool error = true);

signals:
    void loginSucceeded(const QString &userId, const QString &fullName);

private slots:
    void doLogin();
    void doRegister();

private:
    QLineEdit *m_user = nullptr;
    QLineEdit *m_pwd = nullptr;
    QLabel *m_hint = nullptr;
};

#endif // LOGINPAGE_H
