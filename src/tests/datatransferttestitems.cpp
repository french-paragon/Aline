#include "datatransferttestitems.h"

namespace Aline {
namespace Tests {

DataTransfertTestSubItem::DataTransfertTestSubItem(QString ref, DataTransfertTestItem *parent) :
    EditableItem(ref, parent),
    _float_prop(0.0),
    _str_prop(""),
    _enum_prop(TestEnum::Fizz),
    _date_prop(QDate(1970, 01, 01))
{

}

QString DataTransfertTestSubItem::getTypeId() const {
    return TypeId;
}
QString DataTransfertTestSubItem::getTypeName() const {
    return "DataTransfertTestSubItem";
}

QString DataTransfertTestSubItem::iconInternalUrl() const {
    return "";
}

bool DataTransfertTestSubItem::checkItemsAreEquivalent(DataTransfertTestSubItem* other) {

    if (other == nullptr) {
        return false;
    }

    if (other->_float_prop != _float_prop) {
        return false;
    }

    if (other->_str_prop != _str_prop) {
        return false;
    }

    if (other->_date_prop != _date_prop) {
        return false;
    }

    if (other->_enum_prop != _enum_prop) {
        return false;
    }

    if (other->_map_prop != _map_prop) {
        return false;
    }

    return true;

}

float DataTransfertTestSubItem::float_prop() const
{
    return _float_prop;
}

void DataTransfertTestSubItem::setFloat_prop(float newFloat_prop)
{
    if (qFuzzyCompare(_float_prop, newFloat_prop))
        return;
    _float_prop = newFloat_prop;
    Q_EMIT float_propChanged();
}

QString DataTransfertTestSubItem::str_prop() const
{
    return _str_prop;
}

void DataTransfertTestSubItem::setStr_prop(const QString &newStr_prop)
{
    if (_str_prop == newStr_prop)
        return;
    _str_prop = newStr_prop;
    Q_EMIT str_propChanged();
}

DataTransfertTestSubItem::TestEnum DataTransfertTestSubItem::enum_prop() const
{
    return _enum_prop;
}

void DataTransfertTestSubItem::setEnum_prop(const TestEnum &newEnum_prop)
{
    if (_enum_prop == newEnum_prop)
        return;
    _enum_prop = newEnum_prop;
    Q_EMIT enum_propChanged();
}

QDate DataTransfertTestSubItem::date_prop() const
{
    return _date_prop;
}

void DataTransfertTestSubItem::setDate_prop(const QDate &newDate_prop)
{
    if (_date_prop == newDate_prop)
        return;
    _date_prop = newDate_prop;
    Q_EMIT date_propChanged();
}

QVariantMap DataTransfertTestSubItem::map_prop() const {
    QVariantMap ret;
    QStringList keys = _map_prop.keys();

    for (QString const& key : keys) {
        ret[key] = _map_prop[key];
    }
    return ret;
}
void DataTransfertTestSubItem::setMap_prop(QVariantMap const& newMap_prop) {
    QMap<QString, QString> val;
    QStringList keys = newMap_prop.keys();

    for (QString const& key : keys) {
        val[key] = newMap_prop[key].toString();
    }

    if (val == _map_prop) {
        return;
    }

    _map_prop = val;
    Q_EMIT map_propChanged();
}

QMap<QString, QString> DataTransfertTestSubItem::mappedItems() const {
    return _map_prop;
}
void DataTransfertTestSubItem::setMapItem(QString key, QString item) {
    if (_map_prop.contains(key)) {
        if (_map_prop[key] == item) {
            return;
        }
    }

    _map_prop[key] = item;
    Q_EMIT map_propChanged();

}
void DataTransfertTestSubItem::clearMapItem(QString key) {
    if (!_map_prop.contains(key)) {
        return;
    }

    _map_prop.remove(key);
    Q_EMIT map_propChanged();
}

DataTransfertTestItem::DataTransfertTestItem(QString ref, EditableItemManager *parent) :
    EditableItem(ref, parent),
    _int_property(0),
    _str_property(""),
    _scalar_subitem_prop(nullptr)
{

}

QString DataTransfertTestItem::getTypeId() const {
    return TypeId;
}
QString DataTransfertTestItem::getTypeName() const {
    return tr("DataTransfertTestItem");
}

QString DataTransfertTestItem::iconInternalUrl() const {
    return "";
}

bool DataTransfertTestItem::checkItemsAreEquivalent(DataTransfertTestItem* other) {

    if (other == nullptr) {
        return false;
    }

    if (other->_int_property != _int_property) {
        return false;
    }

    if (other->_str_property != _str_property) {
        return false;
    }

    if (other->_items_list_prop.size() != _items_list_prop.size()) {
        return false;
    }

    if (_scalar_subitem_prop == nullptr and other->_scalar_subitem_prop != nullptr) {
        return false;
    } else if (other->_scalar_subitem_prop == nullptr and _scalar_subitem_prop != nullptr) {
        return false;
    } else if (_scalar_subitem_prop != nullptr and !_scalar_subitem_prop->checkItemsAreEquivalent(other->_scalar_subitem_prop)) {
        return false;
    }

    if (_list_prop != other->_list_prop) {
        return false;
    }

    QSet<int> matchesFound;

    for (int i = 0; i < _items_list_prop.size(); i++) {
        DataTransfertTestSubItem* source = qobject_cast<DataTransfertTestSubItem*>(_items_list_prop[i]);
        bool foundMatch = false;
        for (int j = 0; j < _items_list_prop.size(); j++) {
            if (matchesFound.contains(j)) {
                continue;
            }
            DataTransfertTestSubItem* target = qobject_cast<DataTransfertTestSubItem*>(other->_items_list_prop[i]);
            if (source->checkItemsAreEquivalent(target)) {
                foundMatch = true;
                matchesFound.insert(j);
            }
        }

        if (!foundMatch) {
            return false;
        }
    }

    matchesFound.clear();

    for (int i = 0; i < _items_qlist_prop.size(); i++) {
        DataTransfertTestSubItem* source = qobject_cast<DataTransfertTestSubItem*>(_items_qlist_prop[i]);
        bool foundMatch = false;
        for (int j = 0; j < _items_qlist_prop.size(); j++) {
            if (matchesFound.contains(j)) {
                continue;
            }
            DataTransfertTestSubItem* target = qobject_cast<DataTransfertTestSubItem*>(other->_items_qlist_prop[i]);
            if (source->checkItemsAreEquivalent(target)) {
                foundMatch = true;
                matchesFound.insert(j);
            }
        }

        if (!foundMatch) {
            return false;
        }
    }

    return true;

}

int DataTransfertTestItem::int_property() const
{
    return _int_property;
}

void DataTransfertTestItem::setInt_property(int newInt_property)
{
    if (_int_property == newInt_property)
        return;
    _int_property = newInt_property;
    Q_EMIT int_propertyChanged();
}

QString DataTransfertTestItem::str_property() const
{
    return _str_property;
}

void DataTransfertTestItem::setStr_property(const QString &newStr_property)
{
    if (_str_property == newStr_property)
        return;
    _str_property = newStr_property;
    Q_EMIT str_propertyChanged();
}

EditableItemList DataTransfertTestItem::items_list_prop() const {
    return _items_list_prop;
}
void DataTransfertTestItem::set_items_list_prop(EditableItemList const& list) {

    bool changed = setEditableItemListUnsorted(list, _items_list_prop);
    if (changed) {
        Q_EMIT items_list_propChanged();
    }
}

void DataTransfertTestItem::addListSubItem(DataTransfertTestSubItem* newItem) {

    for (int i = 0; i < _items_list_prop.size(); i++) {
        if (_items_list_prop[i] == newItem) {
            return;
        }
    }

    insertSubItem(newItem);
    _items_list_prop.pushBackItem(newItem);
    Q_EMIT items_list_propChanged();
}
void DataTransfertTestItem::removeListSubItem(DataTransfertTestSubItem* item) {

    bool found = false;
    for (int i = 0; i < _items_list_prop.size(); i++) {
        if (_items_list_prop[i] == item) {
            found = true;
            break;
        }
    }

    if (!found) {
        return;
    }

    removeSubItemRef(item);
    _items_list_prop.removeItem(item);
    Q_EMIT items_list_propChanged();
}
void DataTransfertTestItem::clearSubItemList() {

    QVector<EditableItem*> items;
    items.reserve(_items_list_prop.size());

    for (int i = 0; i < _items_list_prop.size(); i++) {
        items.push_back(_items_list_prop[i]);
    }

    for (EditableItem* item : items) {
        _items_list_prop.removeItem(item);
    }
    Q_EMIT items_list_propChanged();

}

QStringList DataTransfertTestItem::str_list_prop() const
{
    return _list_prop;
}

void DataTransfertTestItem::set_str_list_prop(const QStringList &newList_prop)
{
    if (_list_prop == newList_prop)
        return;
    _list_prop = newList_prop;
    Q_EMIT str_list_propChanged();
}

EditableItem *DataTransfertTestItem::scalar_subitem_prop() const
{
    return _scalar_subitem_prop;
}

void DataTransfertTestItem::setScalar_subitem_prop(Aline::EditableItem* newScalar_subitem_prop)
{

    DataTransfertTestSubItem* newItem = qobject_cast<DataTransfertTestSubItem*>(newScalar_subitem_prop);

    if (newItem == nullptr and newScalar_subitem_prop != nullptr) {
        newScalar_subitem_prop->deleteLater();
    }

    if (_scalar_subitem_prop == newItem)
        return;
    if (_scalar_subitem_prop != nullptr) {
        _scalar_subitem_prop->deleteLater();
    }
    _scalar_subitem_prop = newItem;
    Q_EMIT scalar_subitem_propChanged();
}

QList<EditableItem *> DataTransfertTestItem::items_qlist_prop() const
{
    return _items_qlist_prop;
}

void DataTransfertTestItem::setItems_qlist_prop(const QList<EditableItem *> &newItems_qlist_prop)
{
    if (_items_qlist_prop == newItems_qlist_prop)
        return;
    _items_qlist_prop = newItems_qlist_prop;
    Q_EMIT items_qlist_propChanged();
}

void DataTransfertTestItem::addQListSubItem(DataTransfertTestSubItem* newItem) {

    for (int i = 0; i < _items_qlist_prop.size(); i++) {
        if (_items_qlist_prop[i] == newItem) {
            return;
        }
    }

    insertSubItem(newItem);
    _items_qlist_prop.append(newItem);
    Q_EMIT items_qlist_propChanged();
}
void DataTransfertTestItem::removeQListSubItem(DataTransfertTestSubItem* item) {

    bool found = false;
    for (int i = 0; i < _items_qlist_prop.size(); i++) {
        if (_items_qlist_prop[i] == item) {
            found = true;
            break;
        }
    }

    if (!found) {
        return;
    }

    removeSubItemRef(item);
    _items_qlist_prop.removeAll(item);
    Q_EMIT items_qlist_propChanged();
}
void DataTransfertTestItem::clearSubItemQList() {

    QVector<EditableItem*> items;
    items.reserve(_items_qlist_prop.size());

    for (int i = 0; i < _items_qlist_prop.size(); i++) {
        items.push_back(_items_qlist_prop[i]);
    }

    for (EditableItem* item : items) {
        _items_qlist_prop.removeAll(item);
    }

    Q_EMIT items_qlist_propChanged();

}

} // namespace Tests
} // namespace Aline
