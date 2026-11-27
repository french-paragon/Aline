#ifndef DATATRANSFERTTESTITEMS_H
#define DATATRANSFERTTESTITEMS_H

/*This file is part of the project Aline

Copyright (C) 2026 Paragon <french.paragon@gmail.com>

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "../model/editableitem.h"

#include "../model/editableitemfactory.h"
#include "../model/editableitemlist.h"

#include <QDate>

namespace Aline {
namespace Tests {

class DataTransfertTestItem;

class DataTransfertTestSubItem : public EditableItem
{
    Q_OBJECT
public:
    static constexpr char TypeId[] = "DataTransfertTestSubItem";

    enum TestEnum {
        Foo,
        Bar,
        Fizz,
        Buzz
    };

    Q_ENUM(TestEnum);

    DataTransfertTestSubItem(QString ref, DataTransfertTestItem *parent = nullptr);

    using Factory = EditableSubItemTemplateFactory<DataTransfertTestSubItem, DataTransfertTestItem>;

    virtual QString getTypeId() const override;
    virtual QString getTypeName() const override;

    virtual QString iconInternalUrl() const override;

    bool checkItemsAreEquivalent(DataTransfertTestSubItem* other);

    float float_prop() const;
    void setFloat_prop(float newFloat_prop);

    QString str_prop() const;
    void setStr_prop(const QString &newStr_prop);

    TestEnum enum_prop() const;
    void setEnum_prop(const TestEnum &newEnum_prop);

    QDate date_prop() const;
    void setDate_prop(const QDate &newDate_prop);

    QVariantMap map_prop() const;
    void setMap_prop(QVariantMap const& newMap_prop);

    QMap<QString, QString> mappedItems() const;
    void setMapItem(QString key, QString item);
    void clearMapItem(QString key);

Q_SIGNALS:

    void float_propChanged();

    void str_propChanged();

    void enum_propChanged();

    void date_propChanged();

    void map_propChanged();

protected:

    float _float_prop;
    QString _str_prop;

    TestEnum _enum_prop;
    QDate _date_prop;

    QMap<QString, QString> _map_prop;

private:
    Q_PROPERTY(float float_prop READ float_prop WRITE setFloat_prop NOTIFY float_propChanged FINAL)
    Q_PROPERTY(QString str_prop READ str_prop WRITE setStr_prop NOTIFY str_propChanged FINAL)
    Q_PROPERTY(TestEnum enum_prop READ enum_prop WRITE setEnum_prop NOTIFY enum_propChanged FINAL)
    Q_PROPERTY(QDate date_prop READ date_prop WRITE setDate_prop NOTIFY date_propChanged FINAL)
    Q_PROPERTY(QVariantMap map_prop READ map_prop WRITE setMap_prop NOTIFY map_propChanged FINAL)
};

class DataTransfertTestItem : public EditableItem
{
    Q_OBJECT
public:

    static constexpr char TypeId[] = "DataTransfertTestItem";
    DataTransfertTestItem(QString ref, EditableItemManager *parent = nullptr);

    using Factory = EditableItemTemplateFactory<DataTransfertTestItem, false>;

    virtual QString getTypeId() const override;
    virtual QString getTypeName() const override;

    virtual QString iconInternalUrl() const override;

    bool checkItemsAreEquivalent(DataTransfertTestItem* other);

    int int_property() const;
    void setInt_property(int newInt_property);

    QString str_property() const;
    void setStr_property(const QString &newStr_property);

    EditableItemList items_list_prop() const;
    void set_items_list_prop(EditableItemList const& list);

    void addListSubItem(DataTransfertTestSubItem* newItem);
    void removeListSubItem(DataTransfertTestSubItem* item);
    void clearSubItemList();

    QStringList str_list_prop() const;
    void set_str_list_prop(const QStringList &newList_prop);

    EditableItem* scalar_subitem_prop() const;
    void setScalar_subitem_prop(EditableItem* newScalar_subitem_prop);

    QList<EditableItem *> items_qlist_prop() const;
    void setItems_qlist_prop(const QList<EditableItem *> &newItems_qlist_prop);

    void addQListSubItem(DataTransfertTestSubItem* newItem);
    void removeQListSubItem(DataTransfertTestSubItem* item);
    void clearSubItemQList();

Q_SIGNALS:

    void int_propertyChanged();
    void str_propertyChanged();

    void items_list_propChanged();

    void str_list_propChanged();

    void scalar_subitem_propChanged();

    void items_qlist_propChanged();

protected:

    int _int_property;
    QString _str_property;

    EditableItemList _items_list_prop;
    QList<EditableItem*> _items_qlist_prop;
    QStringList _list_prop;

    DataTransfertTestSubItem* _scalar_subitem_prop;

private:
    Q_PROPERTY(int int_property READ int_property WRITE setInt_property NOTIFY int_propertyChanged FINAL)
    Q_PROPERTY(QString str_property READ str_property WRITE setStr_property NOTIFY str_propertyChanged FINAL)
    Q_PROPERTY(Aline::EditableItemList items_list_prop READ items_list_prop WRITE set_items_list_prop NOTIFY items_list_propChanged FINAL)
    Q_PROPERTY(QStringList str_list_prop READ str_list_prop WRITE set_str_list_prop NOTIFY str_list_propChanged FINAL)
    Q_PROPERTY(Aline::EditableItem* scalar_subitem_prop READ scalar_subitem_prop WRITE setScalar_subitem_prop NOTIFY scalar_subitem_propChanged FINAL)
    Q_PROPERTY(QList<Aline::EditableItem*> items_qlist_prop READ items_qlist_prop WRITE setItems_qlist_prop NOTIFY items_qlist_propChanged FINAL)
};


} // namespace Tests
} // namespace Aline

#endif // DATATRANSFERTTESTITEMS_H
