#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class QLabel;
class QAction;
class QToolBar;
class LoginPage;
class WelcomePage;
class PatientPage;
class DoctorPage;
class DepartmentPage;
class HistoryPage;

/**
 * 主窗口：QStackedWidget 管理多个页面，顶部工具栏代码化构建。
 * 页面之间只通过信号槽通信，登录状态与当前用户存在 DBManager 里。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    enum Page { PageLogin, PageWelcome, PagePatient, PageDoctor, PageDepartment, PageHistory };

    void setupUi();
    void setupToolBar();
    void setupStatusBar();
    void applyStyle();
    void showPage(Page page);
    void updateChrome(Page page);

private slots:
    void onLoginSucceeded(const QString &userId, const QString &fullName);
    void onLogout();
    void onBack();
    void showStatus(const QString &text);

private:
    QStackedWidget *m_stack = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_userInfo = nullptr;
    QToolBar *m_topBar = nullptr;
    QAction *m_actBack = nullptr;
    QAction *m_actLogout = nullptr;

    LoginPage *m_login = nullptr;
    WelcomePage *m_welcome = nullptr;
    PatientPage *m_patient = nullptr;
    DoctorPage *m_doctor = nullptr;
    DepartmentPage *m_department = nullptr;
    HistoryPage *m_history = nullptr;
};

#endif // MAINWINDOW_H
