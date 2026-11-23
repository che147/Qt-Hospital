#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QString>

/**
 * 数据库访问的统一入口（单例）。
 * 负责：定位 db 文件、打开连接、保存错误信息、记录当前登录用户、写操作日志。
 * 界面层不直接持有 QSqlDatabase，只通过本类拿连接，避免多处重复打开。
 */
class DBManager
{
public:
    static DBManager &instance();

    bool open(const QString &dbPath = QString());
    void close();
    bool isOpen() const;

    QString lastError() const { return m_lastError; }

    QString userId() const { return m_userId; }
    QString userName() const { return m_userName; }
    void setCurrentUser(const QString &id, const QString &name);

    /** 写一条操作记录到 History 表；失败只返回 false，不影响主流程 */
    bool logEvent(const QString &event);

    static QString databasePath();

private:
    DBManager() = default;
    QString m_lastError;
    QString m_userId;
    QString m_userName;
};

#endif // DBMANAGER_H
