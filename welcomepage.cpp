#include "welcomepage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QPushButton *makeEntry(const QString &text, QWidget *parent)
{
    auto *btn = new QPushButton(text, parent);
    btn->setProperty("role", "entry");
    btn->setMinimumSize(180, 130);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}
} // namespace

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *tip = new QLabel(QStringLiteral("请选择要进入的功能模块"), this);
    tip->setObjectName("subTitle");
    tip->setAlignment(Qt::AlignCenter);

    auto *btnDept    = makeEntry(QStringLiteral("科室管理"), this);
    auto *btnDoctor  = makeEntry(QStringLiteral("医生管理"), this);
    auto *btnPatient = makeEntry(QStringLiteral("患者管理"), this);
    auto *btnHistory = makeEntry(QStringLiteral("操作记录"), this);
    btnDept->setObjectName("btnEntryDept");
    btnDoctor->setObjectName("btnEntryDoctor");
    btnPatient->setObjectName("btnEntryPatient");
    btnHistory->setObjectName("btnEntryHistory");

    auto *row = new QHBoxLayout;
    row->setSpacing(36);
    row->addStretch();
    row->addWidget(btnDept);
    row->addWidget(btnDoctor);
    row->addWidget(btnPatient);
    row->addWidget(btnHistory);
    row->addStretch();

    m_userLabel = new QLabel(this);
    m_userLabel->setObjectName("footerInfo");
    m_userLabel->setAlignment(Qt::AlignCenter);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(40, 30, 40, 24);
    root->addWidget(tip);
    root->addStretch();
    root->addLayout(row);
    root->addStretch();
    root->addWidget(m_userLabel);

    connect(btnDept,    &QPushButton::clicked, this, &WelcomePage::openDepartment);
    connect(btnDoctor,  &QPushButton::clicked, this, &WelcomePage::openDoctor);
    connect(btnPatient, &QPushButton::clicked, this, &WelcomePage::openPatient);
    connect(btnHistory, &QPushButton::clicked, this, &WelcomePage::openHistory);
}

void WelcomePage::setUser(const QString &fullName)
{
    m_userLabel->setText(QStringLiteral("当前用户：%1        开发者：翁丞贤    学号：2023415100130"
                                        "        24 软件工程 4 班")
                             .arg(fullName));
}
