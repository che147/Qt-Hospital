#ifndef DELEGATES_H
#define DELEGATES_H

#include <QStyledItemDelegate>

/**
 * 性别列代理：0=女，1=男。
 * 数据库里存整数，界面上显示/编辑成年月中文，展示与录入都由代理统一处理，
 * 避免在每个页面的代码里散落 "if (sex == 1)" 这种转换。
 */
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit SexDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    QString displayText(const QVariant &value, const QLocale &locale) const override;
};

/** 日期列代理：数据库 TEXT 存 yyyy-MM-dd，编辑器用日历控件 */
class DateDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DateDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
};

#endif // DELEGATES_H
