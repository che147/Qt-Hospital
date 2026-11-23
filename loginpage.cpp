#include "loginpage.h"

#include "dbmanager.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QStyle>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    auto *card = new QFrame(this);
    card->setObjectName("card");
    card->setFixedWidth(460);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), card);
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);

    m_user = new QLineEdit(card);
    m_user->setObjectName("editUser");
    m_user->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_user->setClearButtonEnabled(true);

    m_pwd = new QLineEdit(card);
    m_pwd->setObjectName("editPwd");
    m_pwd->setPlaceholderText(QStringLiteral("请输入密码"));
    m_pwd->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(14);
    form->addRow(QStringLiteral("用户名："), m_user);
    form->addRow(QStringLiteral("密  码："), m_pwd);

    auto *btnRegister = new QPushButton(QStringLiteral("注册"), card);
    btnRegister->setProperty("role", "ghost");
    auto *btnLogin   = new QPushButton(QStringLiteral("登录"), card);
    btnLogin->setObjectName("btnLogin");
    btnLogin->setProperty("role", "primary");
    btnLogin->setDefault(true);

    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(btnRegister);
    btnRow->addWidget(btnLogin);
    btnRow->addStretch();
    btnRow->setSpacing(40);

    m_hint = new QLabel(card);
    m_hint->setObjectName("hintLabel");
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setWordWrap(true);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(48, 40, 48, 32);
    cardLayout->setSpacing(24);
    cardLayout->addWidget(title);
    cardLayout->addSpacing(10);
    cardLayout->addLayout(form);
    cardLayout->addLayout(btnRow);
    cardLayout->addWidget(m_hint);

    auto *root = new QVBoxLayout(this);
    root->addStretch();
    auto *centerRow = new QHBoxLayout;
    centerRow->addStretch();
    centerRow->addWidget(card);
    centerRow->addStretch();
    root->addLayout(centerRow);
    root->addStretch();

    connect(btnLogin, &QPushButton::clicked, this, &LoginPage::doLogin);
    connect(m_pwd, &QLineEdit::returnPressed, this, &LoginPage::doLogin);
    connect(m_user, &QLineEdit::returnPressed, this, &LoginPage::doLogin);
    connect(btnRegister, &QPushButton::clicked, this, &LoginPage::doRegister);
}

void LoginPage::reset()
{
    m_user->clear();
    m_pwd->clear();
    m_hint->clear();
    m_user->setFocus();
}

void LoginPage::focusUser()
{
    m_user->setFocus();
}

void LoginPage::setHint(const QString &text, bool error)
{
    m_hint->setText(text);
    m_hint->setProperty("error", error);
    m_hint->style()->unpolish(m_hint);
    m_hint->style()->polish(m_hint);
}

void LoginPage::doLogin()
{
    const QString name = m_user->text().trimmed();
    const QString pwd  = m_pwd->text();

    // 空值先拦住，不把空条件丢给数据库查询
    if (name.isEmpty() || pwd.isEmpty()) {
        setHint(QStringLiteral("用户名和密码不能为空"));
        return;
    }

    QSqlQuery q(QSqlDatabase::database("hospital_conn"));
    q.prepare("SELECT ID, FULLNAME FROM \"User\" WHERE USERNAME = ? AND PASSWORD = ?");
    q.addBindValue(name);
    q.addBindValue(pwd);

    if (!q.exec()) {
        setHint(QStringLiteral("查询失败：%1").arg(q.lastError().text()));
        return;
    }

    if (!q.next()) {
        // 账号或密码错误：记录失败日志（此时还没有用户 ID，写 NULL）
        DBManager::instance().logEvent(QStringLiteral("登录失败：用户名 %1").arg(name));
        setHint(QStringLiteral("用户名或密码错误，请重新输入"));
        m_pwd->selectAll();
        m_pwd->setFocus();
        return;
    }

    const QString id = q.value(0).toString();
    const QString fullName = q.value(1).toString();
    DBManager::instance().setCurrentUser(id, fullName);
    DBManager::instance().logEvent(QStringLiteral("用户 %1 登录成功").arg(fullName));
    setHint(QString());
    emit loginSucceeded(id, fullName);
}

void LoginPage::doRegister()
{
    QMessageBox::information(this, QStringLiteral("注册"),
                             QStringLiteral("本系统为教学演示版本，账号由管理员在数据库中统一维护。\n"
                                            "如需新增账号，请在 Navicat 的 User 表中插入记录。"));
}
