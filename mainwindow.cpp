#include "mainwindow.h"

#include "dbmanager.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "loginpage.h"
#include "patientpage.h"
#include "welcomepage.h"

#include <QAction>
#include <QLabel>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    setupToolBar();
    setupStatusBar();
    applyStyle();
    showPage(PageLogin);
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("医院诊疗系统 —— Qt 实验三"));
    resize(1180, 760);
    setMinimumSize(1000, 640);

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_login      = new LoginPage(this);
    m_welcome    = new WelcomePage(this);
    m_patient    = new PatientPage(this);
    m_doctor     = new DoctorPage(this);
    m_department = new DepartmentPage(this);
    m_history    = new HistoryPage(this);

    m_login->setObjectName("pageLogin");
    m_welcome->setObjectName("pageWelcome");
    m_patient->setObjectName("pagePatient");
    m_doctor->setObjectName("pageDoctor");
    m_department->setObjectName("pageDepartment");
    m_history->setObjectName("pageHistory");

    m_stack->addWidget(m_login);        // 0
    m_stack->addWidget(m_welcome);      // 1
    m_stack->addWidget(m_patient);      // 2
    m_stack->addWidget(m_doctor);       // 3
    m_stack->addWidget(m_department);   // 4
    m_stack->addWidget(m_history);      // 5

    connect(m_login, &LoginPage::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_welcome, &WelcomePage::openPatient,    this, [this] { showPage(PagePatient); });
    connect(m_welcome, &WelcomePage::openDoctor,     this, [this] { showPage(PageDoctor); });
    connect(m_welcome, &WelcomePage::openDepartment, this, [this] { showPage(PageDepartment); });
    connect(m_welcome, &WelcomePage::openHistory,    this, [this] { showPage(PageHistory); });

    connect(m_patient,    &PatientPage::statusMessage,    this, &MainWindow::showStatus);
    connect(m_doctor,     &DoctorPage::statusMessage,     this, &MainWindow::showStatus);
    connect(m_department, &DepartmentPage::statusMessage, this, &MainWindow::showStatus);
    connect(m_history,    &HistoryPage::statusMessage,    this, &MainWindow::showStatus);
}

void MainWindow::setupToolBar()
{
    m_topBar = new QToolBar(this);
    m_topBar->setObjectName("topBar");
    m_topBar->setMovable(false);
    m_topBar->setFloatable(false);
    m_topBar->setIconSize(QSize(18, 18));
    addToolBar(Qt::TopToolBarArea, m_topBar);

    m_actBack = m_topBar->addAction(QStringLiteral("← 返回"));
    m_actBack->setObjectName("actBack");
    m_actBack->setShortcut(QKeySequence(Qt::AltModifier | Qt::LeftArrow));

    auto *leftSpacer = new QWidget(this);
    leftSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_topBar->addWidget(leftSpacer);

    m_titleLabel = new QLabel(QStringLiteral("登录"), this);
    m_titleLabel->setObjectName("topTitle");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setAutoFillBackground(false);
    m_titleLabel->setAttribute(Qt::WA_TranslucentBackground, true);
    m_titleLabel->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; padding: 2px 12px;"
        "font-size: 15px; font-weight: 600; color: #1f2329;"));
    m_topBar->addWidget(m_titleLabel);

    auto *rightSpacer = new QWidget(this);
    rightSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_topBar->addWidget(rightSpacer);

    m_actLogout = m_topBar->addAction(QStringLiteral("退出登录"));
    m_actLogout->setObjectName("actLogout");
    m_actLogout->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));

    connect(m_actBack, &QAction::triggered, this, &MainWindow::onBack);
    connect(m_actLogout, &QAction::triggered, this, &MainWindow::onLogout);
}

void MainWindow::setupStatusBar()
{
    m_userInfo = new QLabel(QStringLiteral("翁丞贤    2023415100130    24 软件工程 4 班"), this);
    m_userInfo->setObjectName("userInfo");
    statusBar()->addPermanentWidget(m_userInfo);
    statusBar()->showMessage(QStringLiteral("就绪"));
}

void MainWindow::applyStyle()
{
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #f4f5f7; color: #1f2329; }
        QLabel, QCheckBox, QRadioButton { background: transparent; }
        QDialog { background: #f7f8fa; }
        QFrame#card { background: #ffffff; border: 1px solid #e3e5e8; border-radius: 10px; }
        QLabel#pageTitle { font-size: 22px; font-weight: 600; }
        QLabel#subTitle  { color: #5a6472; font-size: 14px; }
        QLabel#hintLabel { color: #d93026; min-height: 20px; }
        QLabel#hintLabel[error="false"] { color: #1a7f37; }
        QLabel#countLabel { color: #5a6472; padding-left: 2px; }
        QLabel#footerInfo { color: #5a6472; padding: 6px; }
        QLabel#userInfo   { color: #5a6472; padding-right: 12px; }

        QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox {
            background: #ffffff; border: 1px solid #d0d3d9; border-radius: 6px;
            padding: 7px 10px; selection-background-color: #2f6fed;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus,
        QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid #2f6fed; }
        QLineEdit#searchEdit { padding: 5px 8px; }

        QPushButton[role="primary"] {
            background: #2f6fed; color: #ffffff; border: none; border-radius: 6px;
            padding: 9px 30px; font-weight: 600;
        }
        QPushButton[role="primary"]:hover { background: #1f5ed8; }
        QPushButton[role="ghost"] {
            background: #ffffff; border: 1px solid #d0d3d9; border-radius: 6px;
            padding: 9px 26px;
        }
        QPushButton[role="ghost"]:hover { border-color: #2f6fed; color: #2f6fed; }
        QPushButton[role="entry"] {
            background: #ffffff; border: 1px solid #e3e5e8; border-radius: 10px;
            font-size: 16px; font-weight: 600;
        }
        QPushButton[role="entry"]:hover { border-color: #2f6fed; color: #2f6fed; }

        QToolBar#topBar {
            background: #ffffff; border: none; border-bottom: 1px solid #e3e5e8;
            padding: 6px 10px; spacing: 10px;
        }
        QToolBar#topBar QToolButton { padding: 5px 12px; border-radius: 6px; }
        QToolBar#topBar QToolButton:hover { background: #eef3ff; color: #2f6fed; }
        QLabel#topTitle { font-size: 15px; font-weight: 600; background: transparent;
                          border: none; padding: 2px 12px; }

        QToolBar#pageToolBar { background: transparent; border: none; spacing: 8px; }
        QToolBar#pageToolBar QToolButton {
            background: #ffffff; border: 1px solid #d0d3d9; border-radius: 6px;
            padding: 6px 16px;
        }
        QToolBar#pageToolBar QToolButton:hover { border-color: #2f6fed; color: #2f6fed; }

        QTableView {
            background: #ffffff; alternate-background-color: #fafbfc;
            border: 1px solid #e3e5e8; border-radius: 6px;
            gridline-color: #eef0f3; selection-background-color: #dbe8ff;
            selection-color: #1f2329;
        }
        QHeaderView::section {
            background: #f7f8fa; padding: 7px 6px; border: none;
            border-bottom: 1px solid #e3e5e8; font-weight: 600;
        }
        QStatusBar { background: #ffffff; border-top: 1px solid #e3e5e8; }
        QStatusBar::item { border: none; }
    )");
}

void MainWindow::showPage(Page page)
{
    m_stack->setCurrentIndex(page);
    updateChrome(page);

    switch (page) {
    case PageWelcome:
        m_welcome->setUser(DBManager::instance().userName());
        break;
    case PagePatient:
        m_patient->refresh();
        break;
    case PageDoctor:
        m_doctor->refresh();
        break;
    case PageDepartment:
        m_department->refresh();
        break;
    case PageHistory:
        m_history->refresh();
        break;
    default:
        break;
    }
}

void MainWindow::updateChrome(Page page)
{
    static const char *titles[] = {"登录", "功能导航", "患者管理", "医生管理", "科室管理", "操作记录"};
    m_titleLabel->setText(QString::fromUtf8(titles[page]));

    const bool loggedIn = page != PageLogin;
    m_actLogout->setVisible(loggedIn);
    m_actBack->setVisible(page != PageLogin && page != PageWelcome);

    if (page == PageLogin)
        m_login->focusUser();
}

void MainWindow::onLoginSucceeded(const QString &userId, const QString &fullName)
{
    Q_UNUSED(userId)
    showStatus(QStringLiteral("登录成功，欢迎 %1").arg(fullName));
    showPage(PageWelcome);
}

void MainWindow::onLogout()
{
    QMessageBox::StandardButton ret = QMessageBox::question(
        this, QStringLiteral("退出登录"), QStringLiteral("确定要退出当前账号吗？"));
    if (ret != QMessageBox::Yes)
        return;

    DBManager::instance().logEvent(QStringLiteral("用户 %1 退出登录")
                                       .arg(DBManager::instance().userName()));
    DBManager::instance().setCurrentUser(QString(), QString());
    m_login->reset();
    showPage(PageLogin);
    showStatus(QStringLiteral("已退出登录"));
}

void MainWindow::onBack()
{
    showPage(PageWelcome);
}

void MainWindow::showStatus(const QString &text)
{
    statusBar()->showMessage(text, 6000);
}
