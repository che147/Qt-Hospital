#include "dbmanager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DBManager &DBManager::instance()
{
    static DBManager mgr;
    return mgr;
}

QString DBManager::databasePath()
{
    // 1) 允许用环境变量指定，便于异常测试（例如指向不存在的文件）
    const QString fromEnv = qEnvironmentVariable("HOSPITAL_DB");
    if (!fromEnv.isEmpty())
        return QDir::toNativeSeparators(fromEnv);

    // 2) 依次在 exe 同级、上级、上上级查找 data/hospital.db
    //    （qmake 在 build 子目录里生成 exe，所以要往上找）
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + "/data/hospital.db",
        appDir + "/../data/hospital.db",
        appDir + "/../../data/hospital.db",
        QDir::currentPath() + "/data/hospital.db"
    };
    for (const QString &p : candidates) {
        const QString native = QDir::toNativeSeparators(QDir::cleanPath(p));
        if (QFileInfo::exists(native))
            return native;
    }
    return QDir::toNativeSeparators(QDir::cleanPath(candidates.first()));
}

bool DBManager::open(const QString &dbPath)
{
    const QString path = dbPath.isEmpty() ? databasePath() : dbPath;

    if (!QFileInfo::exists(path)) {
        m_lastError = QStringLiteral("数据库文件不存在：\n%1\n\n"
                                     "请确认 data/hospital.db 已随程序一起部署，"
                                     "或用环境变量 HOSPITAL_DB 指定数据库路径。")
                          .arg(path);
        return false;
    }

    QSqlDatabase db = QSqlDatabase::contains("hospital_conn")
                          ? QSqlDatabase::database("hospital_conn")
                          : QSqlDatabase::addDatabase("QSQLITE", "hospital_conn");
    db.setDatabaseName(path);

    if (!db.open()) {
        m_lastError = QStringLiteral("无法连接数据库：\n%1\n\nSQLite 错误：%2")
                          .arg(path, db.lastError().text());
        return false;
    }

    // 连接成功后再确认表结构完整，避免只拷了空文件时程序跑起来一堆错误
    QSqlQuery check(db);
    if (!check.exec("SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='Patient'")
        || !check.next() || check.value(0).toInt() == 0) {
        m_lastError = QStringLiteral("数据库已打开，但缺少业务表（Patient 等）：\n%1")
                          .arg(path);
        db.close();
        return false;
    }
    return true;
}

void DBManager::close()
{
    if (QSqlDatabase::contains("hospital_conn")) {
        {
            QSqlDatabase db = QSqlDatabase::database("hospital_conn");
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase("hospital_conn");
    }
    m_userId.clear();
    m_userName.clear();
}

bool DBManager::isOpen() const
{
    return QSqlDatabase::contains("hospital_conn")
           && QSqlDatabase::database("hospital_conn").isOpen();
}

void DBManager::setCurrentUser(const QString &id, const QString &name)
{
    m_userId = id;
    m_userName = name;
}

bool DBManager::logEvent(const QString &event)
{
    if (!isOpen())
        return false;

    QSqlQuery q(QSqlDatabase::database("hospital_conn"));
    q.prepare("INSERT INTO History (USER_ID, EVENT, TIMESTAMP) VALUES (?, ?, ?)");
    if (m_userId.isEmpty())
        q.addBindValue(QVariant(QMetaType(QMetaType::QString)));   // 未登录时写 NULL
    else
        q.addBindValue(m_userId);
    q.addBindValue(event);
    q.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    return q.exec();
}
