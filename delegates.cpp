#include "delegates.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>

// ---------------------------------------------------------------- SexDelegate
SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *box = new QComboBox(parent);
    box->addItem(QStringLiteral("男"), 1);
    box->addItem(QStringLiteral("女"), 0);
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    const int sex = index.data(Qt::EditRole).toInt();
    box->setCurrentIndex(box->findData(sex));
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    model->setData(index, box->currentData().toInt(), Qt::EditRole);
}

QString SexDelegate::displayText(const QVariant &value, const QLocale &locale) const
{
    if (value.isValid() && !value.isNull())
        return value.toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");
    return QStyledItemDelegate::displayText(value, locale);
}

// --------------------------------------------------------------- DateDelegate
DateDelegate::DateDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *DateDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                    const QModelIndex &) const
{
    auto *edit = new QDateEdit(parent);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat("yyyy-MM-dd");
    return edit;
}

void DateDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit)
        return;
    QDate d = QDate::fromString(index.data(Qt::EditRole).toString(), "yyyy-MM-dd");
    if (!d.isValid())
        d = QDate::currentDate();
    edit->setDate(d);
}

void DateDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                const QModelIndex &index) const
{
    auto *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit)
        return;
    model->setData(index, edit->date().toString("yyyy-MM-dd"), Qt::EditRole);
}
