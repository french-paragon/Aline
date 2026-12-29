/*This file is part of the project Aline

Copyright (C) 2022-2025 Paragon <french.paragon@gmail.com>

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

#include "model/editableitem.h"
#include "model/editableitemlist.h"

#include "model/editableitemmanager.h"
#include "model/editableitemfactory.h"

#include "utils/stringutils.h"

#include <QMetaObject>
#include <QEvent>
#include <QThread>
#include <QMetaObject>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QDate>
#include <QDateTime>

namespace Aline {

const std::array<int, 14> EditableItem::AllowedPropertiesTypeId = {QMetaType::Bool,
														  QMetaType::Int,
														  QMetaType::UInt,
														  QMetaType::QReal,
														  QMetaType::QString,
														  QMetaType::QStringList,
														  QMetaType::QPoint,
														  QMetaType::QPointF,
														  QMetaType::QSize,
														  QMetaType::QSizeF,
														  QMetaType::QColor,
                                                          qMetaTypeId<Aline::EditableItem*>(),
                                                          qMetaTypeId<QList<Aline::EditableItem*>>(),
                                                          qMetaTypeId<Aline::EditableItemList>()
														 };

const char* EditableItem::REF_PROP_NAME = "ref";
const char* EditableItem::TYPE_ID_NAME = "type_id";

const char* EditableItem::CHILDREN_PROP_NAME = "ref_childrens";

int EditableItem::registrationCodes = qRegisterMetaType<EditableItem*>() + qRegisterMetaType<QList<EditableItem*>>();

EditableItem::ManagedEditableItemReference& EditableItem::ManagedEditableItemReference::operator=(ManagedEditableItemReference const& other) {

	clearReference(); //clear previous refence

	if (_holder != nullptr) {
		_holder->_managedReferences.removeAll(this);
	}

	_holder = other._holder;
	_ref = other._ref;

	//no need to warn the new item the holder is now referring it, as the previous reference still exist!

	if (_holder != nullptr) {
		_holder->_managedReferences.push_back(this);
	}

	return *this;
}

bool EditableItem::ManagedEditableItemReference::setReference(QString url) {

	if (_holder == nullptr) {
		_ref = url;
		return true;
	}

	//manage the case of loading
	if (!_holder->hasBeenLoadedFromDisk()) {
		_ref = url;
		return true;
	}

	EditableItemManager* manager = _holder->getManager();

	if (manager == nullptr) {
		return false;
	}

	EditableItem* newTarget = manager->loadItemByUrl(url);

	if (newTarget == nullptr and !url.isEmpty()) {
		return false;
	}

	if (!_ref.isEmpty()) {
		if (manager != nullptr) {
			EditableItem* oldTarget = manager->loadItemByUrl(_ref);
			if (oldTarget != nullptr) {
				oldTarget->warnUnrefering(_holder->getFullRefUrl());
			}
		}
	}

	_ref.clear();
	if (newTarget != nullptr) {
		newTarget->warnRefering(_holder->getFullRefUrl());
	}
	_ref = url;
	return true;

}

void EditableItem::ManagedEditableItemReference::clearReference() {

	if (_holder == nullptr) {
		_ref.clear();
		return;
	}

	//manage the case of loading
	if (!_holder->hasBeenLoadedFromDisk()) {
		_ref.clear();
		return;
	}

	if (_holder != nullptr) {

		bool isSoleReference = true;

		for (ManagedEditableItemReference* ref : qAsConst(_holder->_managedReferences)) {
			if (ref == this) {
				continue;
			}

			if (ref->referedItem() == _ref) {
				isSoleReference = false;
				break;
			}
		}

		if (isSoleReference) {
			EditableItemManager* manager = _holder->getManager();

			if (manager != nullptr) {
				EditableItem* oldTarget = manager->loadItemByUrl(_ref);
				if (oldTarget != nullptr) {
					oldTarget->warnUnrefering(_holder->getFullRefUrl());
				}
			}
		}
	}

	_ref.clear();
}

QString EditableItem::simplifyRef(QString ref) {

	return StringUtils::simplifyRef(ref);

}

QThread*  getThread(QObject* obj) {
    if (obj == nullptr) {
        return nullptr;
    }
    return obj->thread();
}

EditableItem::EditableItem(QString ref, Aline::EditableItemManager *parent) :
    QObject(getThread(parent) == QThread::currentThread() ? parent : nullptr),
	_ref(ref),
    _property_set(nullptr),
	_hasUnsavedChanged(false),
	_manager(parent),
	_parentItem(nullptr),
	_changeDetectionIsBlocked(false),
    _hasBeenLoadedFromDisk(true),
    _isSingleton(false)
{
	qRegisterMetaType<Aline::EditableItem*>();

	connect(this, &EditableItem::objectNameChanged, this, &EditableItem::newUnsavedChanges);
	connect(this, &EditableItem::objectNameChanged, this, &EditableItem::onVisibleStateChanged);
	connect(this, &EditableItem::unsavedStateChanged, this, &EditableItem::onVisibleStateChanged);

}

EditableItem::EditableItem(QString ref, Aline::EditableItem *parent) :
    QObject(getThread(parent) == QThread::currentThread() ? parent : nullptr),
	_ref(ref),
    _property_set(nullptr),
	_hasUnsavedChanged(false),
	_manager(nullptr),
	_parentItem(parent),
	_changeDetectionIsBlocked(false),
    _hasBeenLoadedFromDisk(true),
    _isSingleton(false)
{
	qRegisterMetaType<Aline::EditableItem*>();

	connect(this, &EditableItem::objectNameChanged, this, &EditableItem::newUnsavedChanges);
	connect(this, &EditableItem::objectNameChanged, this, &EditableItem::onVisibleStateChanged);
	connect(this, &EditableItem::unsavedStateChanged, this, &EditableItem::onVisibleStateChanged);

}

EditableItem::~EditableItem() {
    if (_property_set != nullptr) {
        delete _property_set;
    }
}

bool EditableItem::autoSave() const {
	return false;
}

void EditableItem::suppress() {

	for (QString const& referentRef : qAsConst(_referentItems)) {
		EditableItem* referent = getManager()->loadItemByUrl(referentRef);

		QString oldUrl = getFullRefUrl();

		if (referent != nullptr) {
			referent->warnReferedRemoved(oldUrl);
			referent->updateDynamicReferences(oldUrl, "");
		}
	}
}

bool EditableItem::save() {

	if (_manager != nullptr) {
		bool status = _manager->saveItem(getRef());

		return status;
	}

	return false;
}

class PropertyNotifyHelper : public QObject {
    Q_OBJECT
public:
    explicit PropertyNotifyHelper(std::function<void()> const& callBack,
                                  QObject* parent = nullptr) :
        QObject(parent),
        _callBack(callBack) {

    }

    QMetaObject::Connection connectMetaMethod(QObject* srcObj, QMetaMethod const& methodDescr) {

        if (!methodDescr.isValid()) {
            return QMetaObject::Connection();
        }

        QMetaMethod targetMethod;
        QMetaObject const* watcherMeta = metaObject();

        int nMethod = watcherMeta->methodCount();

        for (int i = 0; i < nMethod; i++) {
            if (watcherMeta->method(i).name() == "invokeCallback") {
                targetMethod = watcherMeta->method(i);
                break;
            }
        }

        return QObject::connect(srcObj, methodDescr, this, targetMethod);

    }

public Q_SLOTS:
    void invokeCallback() {
        _callBack();
    }

protected:
    std::function<void()> _callBack;
};

template<typename T>
void extendPropertySetWithScalarQProperty(QMetaProperty const& meta_prop,
                                          EditableItem* item,
                                          std::string const& keyName,
                                          DataModelInterface::PropertySet* propertySet) {


    DataModelInterface::Property<T>* prop = new DataModelInterface::Property<T>(propertySet);

    T val = qvariant_cast<T>(meta_prop.read(item));
    prop->setData(val);

    prop->template connect<T>([meta_prop, item] (T const& data) {
        meta_prop.write(item, QVariant::fromValue(data));
    });

    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, prop] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<T>()) {
            return;
        }

        T val = qvariant_cast<T>(valVar);
        prop->setData(val);
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);

}

template<>
void extendPropertySetWithScalarQProperty<QString>(QMetaProperty const& meta_prop,
                                                   EditableItem* item,
                                                   std::string const& keyName,
                                                   DataModelInterface::PropertySet* propertySet) {


    DataModelInterface::Property<std::string>* prop = new DataModelInterface::Property<std::string>(propertySet);

    QString val = meta_prop.read(item).toString();
    prop->setData(val.toStdString());

    prop->connect<std::string>([meta_prop, item] (std::string const& data) {
        meta_prop.write(item, QString::fromStdString(data));
    });


    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, prop] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<QString>()) {
            return;
        }

        std::string val = valVar.toString().toStdString();
        prop->setData(val);
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);

}

/*
 * EditableItemspecialization. It is assumed that the item will not be replaced, if the item has to be replaceable
 * then automatic property set construction is not possible, as the end user will need to provide the proper
 * hooks to build the proper editable item subtype.
 *
 * TODO; look if we want to provide the hooks ourselves, as the type is an actual property of the underlying
 * property set block
 */
template<>
void extendPropertySetWithScalarQProperty<Aline::EditableItem*>(QMetaProperty const& meta_prop,
                                                                 EditableItem* item,
                                                                 std::string const& keyName,
                                                                 DataModelInterface::PropertySet* propertySet) {


    Aline::EditableItem* subItem = qvariant_cast<Aline::EditableItem*>(meta_prop.read(item));

    propertySet->setSubSetConstructorHook([item, keyName, propertySet, meta_prop] (std::string const& key, std::string const& typeInfos) -> DataModelInterface::PropertySet* {

        if (key != keyName) {
            return nullptr;
        }

        Aline::EditableItem* subItem = qvariant_cast<Aline::EditableItem*>(meta_prop.read(item));

        if (subItem != nullptr) {
            return subItem->getPropertySet();
        }

        EditableItemManager* manager = item->getManager();

        if (manager == nullptr) {
            return nullptr;
        }

        EditableItemFactoryManager* factoryManager = manager->factoryManager();

        if (factoryManager == nullptr) {
            return nullptr;
        }

        QString typeId = QString::fromStdString(typeInfos);

        EditableItem* factorizedItem = factoryManager->createSubItem(typeId, QString::fromStdString(key), item);

        if (factorizedItem == nullptr) {
            return nullptr;
        }

        meta_prop.write(item, QVariant::fromValue(factorizedItem));

        return nullptr;

    });

    //react to the element being destroyed in the set
    propertySet->connectPropertyClearWatcher([meta_prop, item] (DataModelInterface::PropertySet::Url const& url,
                                                           DataModelInterface::DataStructureBlock const* block) {

        if (url.size() != 1) {
            return;
        }

        QString ref = QString::fromStdString(url[0]);

        Aline::EditableItem* subItem = qvariant_cast<Aline::EditableItem*>(meta_prop.read(item));

        if (subItem != nullptr) {
            subItem->deleteLater();
        }

        meta_prop.write(item, QVariant::fromValue<Aline::EditableItem*>(nullptr));

    });

    //set the property when is is inserted
    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, propertySet, keyName] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<Aline::EditableItem*>()) {
            return;
        }

        Aline::EditableItem* subItem = qvariant_cast<Aline::EditableItem*>(valVar);

        //TODO: look what we want to do if subItem is not nullptr
        if (subItem != nullptr and !propertySet->contains(keyName)) {
            DataModelInterface::PropertySet* prop = subItem->getPropertySet();
            propertySet->addBlock(keyName, prop);
        } else if (subItem == nullptr) {
            propertySet->clearBlock(keyName);
        }
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    if (subItem == nullptr) {
        return;
    }

    DataModelInterface::PropertySet* prop = subItem->getPropertySet();

    propertySet->addBlock(keyName, prop);

}

template<>
void extendPropertySetWithScalarQProperty<Aline::EditableItemList>(QMetaProperty const& meta_prop,
                                                                   EditableItem* item,
                                                                   std::string const& keyName,
                                                                   DataModelInterface::PropertySet* propertySet) {


    Aline::EditableItemList subItemsList = qvariant_cast<Aline::EditableItemList>(meta_prop.read(item));

    DataModelInterface::PropertySet* listSet = new DataModelInterface::PropertySet;

    listSet->setTypeInfosHook([] () -> std::string {
        return "aline_editable_item_list"; //not so important, we assume we will not have to build/replace these blocks
    });

    for (Aline::EditableItem* subItem : subItemsList) {

        if (subItem == nullptr) {
            continue;
        }

        std::string keyName = subItem->getRef().toStdString();
        DataModelInterface::PropertySet* prop = subItem->getPropertySet();

        listSet->addBlock(keyName, prop);
    }

    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, listSet] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<Aline::EditableItemList>()) {
            return;
        }

        Aline::EditableItemList subItemsList = qvariant_cast<Aline::EditableItemList>(valVar);

        QSet<QString> keysInSet;
        QSet<QString> keysToRemoveInSet;
        QSet<EditableItem*> itemsToAddInSet;

        std::vector<std::string> keys = listSet->keys();

        for (std::string const& key : keys) {
            keysInSet.insert(QString::fromStdString(key));
        }

        keysToRemoveInSet = keysInSet;

        for (Aline::EditableItem* subitem : subItemsList) {
            if (subitem == nullptr) {
                continue;
            }

            QString key = subitem->getRef();

            if (keysInSet.contains(key)) {
                keysToRemoveInSet.remove(key);
            } else {
                itemsToAddInSet.insert(subitem);
            }
        }

        for (QString const& key : keysToRemoveInSet) {
            listSet->clearBlock(key.toStdString());
        }

        for (Aline::EditableItem* subItem : itemsToAddInSet) {

            std::string keyName = subItem->getRef().toStdString();
            DataModelInterface::PropertySet* prop = subItem->getPropertySet();

            listSet->addBlock(keyName, prop);
        }
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    //react to an element being destroyed in the set
    listSet->connectPropertyClearWatcher([meta_prop, item] (DataModelInterface::PropertySet::Url const& url,
                                                           DataModelInterface::DataStructureBlock const* block) {

        if (url.size() != 1) {
            return;
        }

        QString ref = QString::fromStdString(url[0]);

        Aline::EditableItemList subItemsList = qvariant_cast<Aline::EditableItemList>(meta_prop.read(item));

        for (int i = 0; i < subItemsList.size(); i++) {
            if (subItemsList[i]->getRef() == ref) {
                Aline::EditableItem* item = subItemsList[i];
                item->deleteLater();
                subItemsList.removeItem(i);
                break;
            }
        }

        meta_prop.write(item, QVariant::fromValue(subItemsList));

    });

    //react to an element being about to be added in the set
    listSet->setSubSetConstructorHook([meta_prop, item] (std::string const& key, std::string const& typeInfos) -> DataModelInterface::PropertySet* {

        Aline::EditableItemList subItemsList = qvariant_cast<Aline::EditableItemList>(meta_prop.read(item));

        QString qKey = QString::fromStdString(key);

        for (int i = 0; i < subItemsList.size(); i++) {
            if (subItemsList[i]->getRef() == qKey) {
                DataModelInterface::PropertySet* block = subItemsList[i]->getPropertySet();
                return block;
            }
        }

        EditableItemManager* manager = item->getManager();

        if (manager == nullptr) {
            return nullptr;
        }

        EditableItemFactoryManager* factoryManager = manager->factoryManager();

        if (factoryManager == nullptr) {
            return nullptr;
        }

        QString typeId = QString::fromStdString(typeInfos);

        EditableItem* factorizedItem = factoryManager->createSubItem(typeId, qKey, item);

        if (factorizedItem == nullptr) {
            return nullptr;
        }

        subItemsList.pushBackItem(factorizedItem);
        meta_prop.write(item, QVariant::fromValue(subItemsList));

        return factorizedItem->getPropertySet();

    });

    propertySet->addBlock(keyName, listSet);

}



template<>
void extendPropertySetWithScalarQProperty<QList<Aline::EditableItem*>>(QMetaProperty const& meta_prop,
                                                                   EditableItem* item,
                                                                   std::string const& keyName,
                                                                   DataModelInterface::PropertySet* propertySet) {


    QList<Aline::EditableItem*> subItemsList = qvariant_cast<QList<Aline::EditableItem*>>(meta_prop.read(item));

    DataModelInterface::PropertySet* listSet = new DataModelInterface::PropertySet;

    listSet->setTypeInfosHook([] () -> std::string {
        return "aline_editable_item_list"; //not so important, we assume we will not have to build/replace these blocks
    });

    for (Aline::EditableItem* subItem : subItemsList) {

        if (subItem == nullptr) {
            continue;
        }

        std::string keyName = subItem->getRef().toStdString();
        DataModelInterface::PropertySet* prop = subItem->getPropertySet();

        listSet->addBlock(keyName, prop);
    }

    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, listSet] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<QList<Aline::EditableItem*>>()) {
            return;
        }

        QList<Aline::EditableItem*> subItemsList = qvariant_cast<QList<Aline::EditableItem*>>(valVar);

        QSet<QString> keysInSet;
        QSet<QString> keysToRemoveInSet;
        QSet<EditableItem*> itemsToAddInSet;

        std::vector<std::string> keys = listSet->keys();

        for (std::string const& key : keys) {
            keysInSet.insert(QString::fromStdString(key));
        }

        keysToRemoveInSet = keysInSet;

        for (Aline::EditableItem* subitem : subItemsList) {
            if (subitem == nullptr) {
                continue;
            }

            QString key = subitem->getRef();

            if (keysInSet.contains(key)) {
                keysToRemoveInSet.remove(key);
            } else {
                itemsToAddInSet.insert(subitem);
            }
        }

        for (QString const& key : keysToRemoveInSet) {
            listSet->clearBlock(key.toStdString());
        }

        for (Aline::EditableItem* subItem : itemsToAddInSet) {

            std::string keyName = subItem->getRef().toStdString();
            DataModelInterface::PropertySet* prop = subItem->getPropertySet();

            listSet->addBlock(keyName, prop);
        }
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    //react to an element being destroyed in the set
    listSet->connectPropertyClearWatcher([meta_prop, item] (DataModelInterface::PropertySet::Url const& url,
                                                           DataModelInterface::DataStructureBlock const* block) {

        if (url.size() != 1) {
            return;
        }

        QString ref = QString::fromStdString(url[0]);

        QList<Aline::EditableItem*> subItemsList = qvariant_cast<QList<Aline::EditableItem*>>(meta_prop.read(item));

        for (int i = 0; i < subItemsList.size(); i++) {
            if (subItemsList[i]->getRef() == ref) {
                Aline::EditableItem* item = subItemsList[i];
                item->deleteLater();
                subItemsList.removeAt(i);
                break;
            }
        }

        meta_prop.write(item, QVariant::fromValue(subItemsList));

    });

    //react to an element being about to be added in the set
    listSet->setSubSetConstructorHook([meta_prop, item] (std::string const& key, std::string const& typeInfos) -> DataModelInterface::PropertySet* {

        QList<Aline::EditableItem*> subItemsList = qvariant_cast<QList<Aline::EditableItem*>>(meta_prop.read(item));

        QString qKey = QString::fromStdString(key);

        for (int i = 0; i < subItemsList.size(); i++) {
            if (subItemsList[i]->getRef() == qKey) {
                DataModelInterface::PropertySet* block = subItemsList[i]->getPropertySet();
                return block;
            }
        }

        EditableItemManager* manager = item->getManager();

        if (manager == nullptr) {
            return nullptr;
        }

        EditableItemFactoryManager* factoryManager = manager->factoryManager();

        if (factoryManager == nullptr) {
            return nullptr;
        }

        QString typeId = QString::fromStdString(typeInfos);

        EditableItem* factorizedItem = factoryManager->createSubItem(typeId, qKey, item);

        if (factorizedItem == nullptr) {
            return nullptr;
        }

        subItemsList.append(factorizedItem);
        meta_prop.write(item, QVariant::fromValue(subItemsList));

        return factorizedItem->getPropertySet();

    });

    propertySet->addBlock(keyName, listSet);

}

template<>
void extendPropertySetWithScalarQProperty<QStringList>(QMetaProperty const& meta_prop,
                                                       EditableItem* item,
                                                       std::string const& keyName,
                                                       DataModelInterface::PropertySet* propertySet) {

    DataModelInterface::Property<std::string>* prop = new DataModelInterface::Property<std::string>(propertySet);

    auto updatePropValue = [meta_prop, item, prop] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<QStringList>()) {
            return;
        }

        QStringList lst = valVar.toStringList();

        for (QString & str : lst) {
            str.replace("\\", "\\\\"); //encode the '\' character, to avoid having a trailing \ escaping a % it should not.
            str.replace("%", "\\%"); //encode the '%' character, as this is the one we will use as separator when encoding the list.
        }

        if (lst.isEmpty()) {
            prop->setData("");
        } else {
            std::string val = ("%" + lst.join('%')).toStdString();
            prop->setData(val);
        }
    };

    //set initial value
    updatePropValue();

    prop->connect<std::string>([meta_prop, item] (std::string const& data) -> void {

        if (data.empty()) {
            meta_prop.write(item, QStringList());
            return;
        }

        QString str = QString::fromStdString(data);

        QStringList splitted;

        QString current;

        for (int i = 0; i < str.size(); i++) {
            QChar c = str[i];
            if (c == '\\') {
                if (i+1 == str.size()) {
                    //should not happen, in theory
                    current.push_back(c);
                } else {
                    i++;
                    QChar next = str[i];
                    current.push_back(next);
                }
            } else if (c == '%') {
                splitted.push_back(current);
                current.clear();
            } else {
                current.push_back(c);
            }
        }

        splitted.push_back(current);

        if (splitted.first().isEmpty()) {//encoder added a front % to indicate there are strings in the list
            splitted.takeFirst();
        }

        meta_prop.write(item, splitted);
    });


    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper(updatePropValue, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);
}

template<>
void extendPropertySetWithScalarQProperty<QVariantMap>(QMetaProperty const& meta_prop,
                                                       EditableItem* item,
                                                       std::string const& keyName,
                                                       DataModelInterface::PropertySet* propertySet) {

    DataModelInterface::PropertySet* prop = new DataModelInterface::PropertySet(propertySet);

    prop->connectPropertyInsertWatcher([meta_prop, item] (DataModelInterface::PropertySet::Url const& url,
                                                         DataModelInterface::DataStructureBlock const* block) -> void {

        if (url.size() != 1) {
            return;
        }

        std::string const& key = url[0];
        QString qkey = QString::fromStdString(key);

        DataModelInterface::DataStructureBlock::Kind kind = block->dataStructureKind();

        if (kind != DataModelInterface::DataStructureBlock::Property) {
            return;
        }

        DataModelInterface::GenericProperty const* propBlock = static_cast<DataModelInterface::GenericProperty const*>(block);

        std::string data = DataModelInterface::GenericProperty::datumToString(propBlock->data());

        QVariant var = meta_prop.read(item);

        if (!var.canConvert<QVariantMap>()) {
            return;
        }

        QString qdata = QString::fromStdString(data);
        QVariantMap changed = var.toMap();

        if (changed.contains(qkey)) {
            if (changed[qkey] == qdata) {
                return; // no update required
            }
        }

        changed[qkey] = qdata;

        meta_prop.write(item, changed);
    });

    prop->connectChangeWatcher<std::string>([meta_prop, item] (DataModelInterface::PropertySet::Url const& url, std::string const& data) -> void {

        if (url.size() != 1) {
            return;
        }

        std::string const& key = url[0];
        QString qkey = QString::fromStdString(key);

        QVariant var = meta_prop.read(item);

        if (!var.canConvert<QVariantMap>()) {
            return;
        }

        QString qdata = QString::fromStdString(data);
        QVariantMap changed = var.toMap();

        if (changed.contains(qkey)) {
            if (changed[qkey] == qdata) {
                return; // no update required
            }
        }

        changed[qkey] = qdata;

        meta_prop.write(item, changed);
    });

    prop->connectPropertyClearWatcher([meta_prop, item] (DataModelInterface::PropertySet::Url const& url,
                                                         DataModelInterface::DataStructureBlock const* block) -> void {

        if (url.size() != 1) {
            return;
        }

        std::string const& key = url[0];
        QString qkey = QString::fromStdString(key);

        QVariant var = meta_prop.read(item);

        if (!var.canConvert<QVariantMap>()) {
            return;
        }

        QVariantMap changed = var.toMap();

        if (!changed.contains(qkey)) {
            return; // no update required
        }

        changed.remove(qkey);

        meta_prop.write(item, changed);
    });


    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, prop] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<QVariantMap>()) {
            return;
        }

        QVariantMap map = valVar.toMap();

        QStringList mapKeys = map.keys();
        std::vector<std::string> propKeys = prop->keys();
        QStringList qPropKeys;
        qPropKeys.reserve(propKeys.size());
        for (std::string const& str : propKeys) {
            qPropKeys << QString::fromStdString(str);
        }

        QSet<QString> mapKeysSet(mapKeys.begin(), mapKeys.end());
        QSet<QString> propKeysSet(qPropKeys.begin(), qPropKeys.end());

        QSet<QString> toRemove = propKeysSet.subtract(mapKeysSet);

        for (QString const& qkey : toRemove) {
            std::string key = qkey.toStdString();
            prop->clearBlock(key);
        }

        for (QString const& qkey : mapKeys) {
            std::string key = qkey.toStdString();
            QString qval = map[qkey].toString();
            std::string val = qval.toStdString();

            DataModelInterface::DataStructureBlock* block = prop->block(key);

            if (block == nullptr) {
                DataModelInterface::Property<std::string>* subprop = new DataModelInterface::Property<std::string>(prop);
                subprop->setData(val);
                prop->addBlock(key, subprop);
                continue;
            }

            DataModelInterface::DataStructureBlock::Kind kind = block->dataStructureKind();

            if (kind != DataModelInterface::DataStructureBlock::Property) {
                return;
            }

            DataModelInterface::GenericProperty* propBlock = static_cast<DataModelInterface::GenericProperty *>(block);
            propBlock->setData(val);
        }

    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);
}

template<>
void extendPropertySetWithScalarQProperty<QDate>(QMetaProperty const& meta_prop,
                                                 EditableItem* item,
                                                 std::string const& keyName,
                                                 DataModelInterface::PropertySet* propertySet) {

    DataModelInterface::Property<std::string>* prop = new DataModelInterface::Property<std::string>(propertySet);

    prop->connect<std::string>([meta_prop, item] (std::string const& data) -> void {

        if (data.empty()) {
            meta_prop.write(item, QDate());
            return;
        }

        QString str = QString::fromStdString(data);

        QDate date = QDate::fromString(str, "yyyy/MM/dd");

        meta_prop.write(item, date);
    });


    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, prop] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<QDate>()) {
            return;
        }

        QDate lst = valVar.toDate();
        std::string val = lst.toString("yyyy/MM/dd").toStdString();
        prop->setData(val);
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);
}

void extendPropertySetWithEnumQProperty(QMetaProperty const& meta_prop,
                                        EditableItem* item,
                                        std::string const& keyName,
                                        DataModelInterface::PropertySet* propertySet) {

    assert(meta_prop.isEnumType());

    DataModelInterface::Property<std::string>* prop = new DataModelInterface::Property<std::string>(propertySet);

    QMetaEnum mEnum = meta_prop.enumerator();

    QString val = mEnum.valueToKey(meta_prop.read(item).toInt());
    prop->setData(val.toStdString());

    prop->connect<std::string>([meta_prop, item, mEnum] (std::string const& data) -> void {

        if (data.empty()) {
            meta_prop.write(item, QVariant());
            return;
        }

        bool ok = true;
        int enumId = mEnum.keyToValue(data.c_str(), &ok);

        if (!ok) {
            meta_prop.write(item, QVariant());
            return;
        }

        meta_prop.write(item, enumId);
    });


    PropertyNotifyHelper* notifyWatcher = new PropertyNotifyHelper([meta_prop, item, prop, mEnum] () {
        QVariant valVar = meta_prop.read(item);

        if (!valVar.canConvert<int>()) {
            return;
        }

        QString str = mEnum.valueToKey(valVar.toInt());
        std::string val = str.toStdString();
        prop->setData(val);
    }, item);

    notifyWatcher->connectMetaMethod(item, meta_prop.notifySignal());

    propertySet->addBlock(keyName, prop);
}

DataModelInterface::PropertySet* EditableItem::getPropertySet() {

    if (_property_set != nullptr) {
        return _property_set;
    }

    constexpr bool isManagedByTheItem = true;
    _property_set = new DataModelInterface::PropertySet(nullptr, isManagedByTheItem);
    //give clue on the type of the item
    _property_set->setTypeInfosHook([this] () -> std::string {
        return getTypeId().toStdString();
    });

    const QMetaObject* mobj = metaObject();

    for (int i = 0; i < mobj->propertyCount(); i++) {

        QMetaProperty mProp = mobj->property(i);

        connectGenericQPropertyToPropertySet(this, mProp, _property_set);

    }

    return _property_set;
}

bool EditableItem::connectGenericQPropertyToPropertySet(Aline::EditableItem* srcItem, QMetaProperty const& propDescr, DataModelInterface::PropertySet* propSet) {

    if (!propDescr.isStored(srcItem)) {
        return true;
    }

    if (propDescr.isConstant()) {
        return true;
    }

    //used for debug
    assert(propDescr.isReadable());
    assert(propDescr.isWritable());
    assert(propDescr.hasNotifySignal());

    if (!propDescr.isReadable() or !propDescr.isWritable() or !propDescr.hasNotifySignal()) {
        return false;
    }

    std::string keyName = propDescr.name();

    if (propDescr.isEnumType()) {
        extendPropertySetWithEnumQProperty(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<Aline::EditableItem*>()) {
        extendPropertySetWithScalarQProperty<Aline::EditableItem*>(propDescr, srcItem, keyName, propSet);
    } else if (propDescr.userType() == qMetaTypeId<Aline::EditableItemList>()) {
        extendPropertySetWithScalarQProperty<Aline::EditableItemList>(propDescr, srcItem, keyName, propSet);
    } else if (propDescr.userType() == qMetaTypeId<QList<Aline::EditableItem*>>()) {
        extendPropertySetWithScalarQProperty<QList<Aline::EditableItem*>>(propDescr, srcItem, keyName, propSet);
    } else if (propDescr.userType() == qMetaTypeId<bool>()) {
        extendPropertySetWithScalarQProperty<bool>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<int8_t>()) {
        extendPropertySetWithScalarQProperty<int8_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<uint8_t>()) {
        extendPropertySetWithScalarQProperty<uint8_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<int16_t>()) {
        extendPropertySetWithScalarQProperty<int16_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<uint16_t>()) {
        extendPropertySetWithScalarQProperty<uint16_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<int32_t>()) {
        extendPropertySetWithScalarQProperty<int32_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<uint32_t>()) {
        extendPropertySetWithScalarQProperty<uint32_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<int64_t>()) {
        extendPropertySetWithScalarQProperty<int64_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<uint64_t>()) {
        extendPropertySetWithScalarQProperty<uint64_t>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<float>()) {
        extendPropertySetWithScalarQProperty<float>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<double>()) {
        extendPropertySetWithScalarQProperty<double>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<QString>()) {
        extendPropertySetWithScalarQProperty<QString>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<QStringList>()) {
        extendPropertySetWithScalarQProperty<QStringList>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<QVariantMap>()) {
        extendPropertySetWithScalarQProperty<QVariantMap>(propDescr, srcItem, keyName, propSet);

    } else if (propDescr.userType() == qMetaTypeId<QDate>()) {
        extendPropertySetWithScalarQProperty<QString>(propDescr, srcItem, keyName, propSet);

    } else {
        return false; //unsupported type
    }

    return true;
}

QString EditableItem::editAsTypeId() const {
	return getTypeId();
}

QString EditableItem::getRef() const
{
	return _ref;
}
QString EditableItem::getFullRefUrl() const {

	EditableItem* parent = getParentItem();

	if (parent == nullptr) {
		return getRef();
	}

	return parent->getFullRefUrl() + getManager()->refUrlSeparator() + getRef();

}

bool EditableItem::hasUnsavedChanges() const
{
	return _hasUnsavedChanged;
}

bool EditableItem::acceptChildrens() const {
	return false; //return false by default
}

void EditableItem::changeRef(QString const& newRef) {

	if (newRef != _ref) {
		QString oldRef = _ref;
		QString oldUrl = getFullRefUrl();
		_ref = newRef;
		QString newUrl = getFullRefUrl();

		for (QString const& referentRef : qAsConst(_referentItems)) {
			EditableItem* referent = getManager()->loadItemByUrl(referentRef);

			if (referent != nullptr) {
				referent->warnReferedRefChanges(oldUrl, newUrl);
				referent->updateDynamicReferences(oldUrl, newUrl);
			}
		}

		for (QString & referingRef : listRefering()) {
			EditableItem* refering = getManager()->loadItemByUrl(referingRef);

			if (refering != nullptr) {
				refering->warnReferentRefChanges(oldUrl, newUrl);
			}
		}

		QList<EditableItem*> childrens = getSubItems();

		for (EditableItem* & child : childrens) {
			child->treatParentRefChange(oldUrl, newUrl);
		}

		Q_EMIT refSwap(oldRef, _ref);
		Q_EMIT refChanged(_ref);
		newUnsavedChanges();
	}

}

void EditableItem::warnRefering(QString referentItemRef) {
    QString url = getFullRefUrl();
    if (url == referentItemRef) {
        return; //the item can refer to itself, but no need to mark it TODO: check if we want to change that in the future
    }
	_referentItems.insert(referentItemRef);
	newUnsavedChanges();
}

void EditableItem::warnReferentRefChanges(QString referentItemOldRef, QString referentItemRef) {
	warnUnrefering(referentItemOldRef);
	warnRefering(referentItemRef);
}

void EditableItem::warnUnrefering(QString referentItemRef) {
	_referentItems.remove(referentItemRef);
	newUnsavedChanges();
}

QList<QString> EditableItem::listRefering() const {

    QList<QString> ret;

    for (ManagedEditableItemReference* ref : _managedReferences) {
        ret.push_back(ref->referedItem());
    }

    return ret;
}

void EditableItem::substituteReferedItem(QString const& newItemRef, QString const& oldItemRef) {

    if (oldItemRef == newItemRef) {
        return;
    }

    EditableItemManager* manager = getManager();

    EditableItem* oldItem = nullptr;
    EditableItem* newItem = nullptr;

    if (manager != nullptr) {
        oldItem = manager->loadItemByUrl(oldItemRef);
        newItem = manager->loadItemByUrl(newItemRef);
    }

    QString url = getFullRefUrl();

    if (oldItem != nullptr) {
        oldItem->warnUnrefering(url);
    }


    warnReferedRefChanges(oldItemRef, newItemRef);
    updateDynamicReferences(oldItemRef, newItemRef);

    if (newItem != nullptr) {
        newItem->warnUnrefering(url);
    }

}

bool EditableItem::canReferedItemBeSubstituted(QString const& newItemRef, QString const& oldItemRef) {
    EditableItemManager* manager = getManager();

    if (manager == nullptr) {
        return false;
    }

    EditableItem* oldItem = manager->loadItemByUrl(oldItemRef);
    EditableItem* newItem = manager->loadItemByUrl(newItemRef);

    if (newItem == nullptr or oldItem == nullptr) {
        return false;
    }

    return newItem->getTypeId() == newItem->getTypeId();
}

QSet<QString> EditableItem::additionalForbiddenReferences() const {
    return {};
}

void EditableItem::treatParentRefChange(QString oldParentUrl, QString newParentUrl) {

	QString oldUrl = oldParentUrl + getManager()->refUrlSeparator() + getRef();
	QString newUrl = newParentUrl + getManager()->refUrlSeparator() + getRef();

	for (QString const& referentRef : qAsConst(_referentItems)) {
		EditableItem* referent = getManager()->loadItemByUrl(referentRef);

		if (referent != nullptr) {
			referent->warnReferedRefChanges(oldUrl, newUrl);
		}
	}

	QList<EditableItem*> childrens = getSubItems();

	for (EditableItem* child : childrens) {
		child->treatParentRefChange(oldUrl, newUrl);
	}

}

void EditableItem::warnReferedRefChanges(QString oldRef, QString newRef) {
	Q_UNUSED(oldRef);
	Q_UNUSED(newRef);
	return;
}
void EditableItem::updateDynamicReferences(QString oldRef, QString newRef) {
	for (ManagedEditableItemReference* ref : qAsConst(_managedReferences)) {
		if (ref->referedItem() == oldRef) {
			ref->_ref = newRef;
		}
	}
}
void EditableItem::warnReferedRemoved(QString ref) {
	Q_UNUSED(ref);
	return;
}

void EditableItem::onVisibleStateChanged() {

	if (!_hasBeenLoadedFromDisk) {
		return; //do not send aggressive notification while the item is loading.
	}

	EditableItemManager* manager = getManager();

	if (manager != nullptr) {
		manager->refreshItemDataDisplay(getFullRefUrl()); //refresh displays
	}

	Q_EMIT visibleStateChanged(_ref);
}

void EditableItem::newUnsavedChanges() {

	if (_changeDetectionIsBlocked) {
		return;
	}

	if (autoSave()) {
		save();
		return;
	}

	bool previous = _hasUnsavedChanged;

	_hasUnsavedChanged = true;

	if (previous != _hasUnsavedChanged) {
		Q_EMIT unsavedStateChanged(_hasUnsavedChanged);
	}
}

void EditableItem::clearHasUnsavedChanges() {
	if (_hasUnsavedChanged) {

		QList<Aline::EditableItem*> items = getSubItems();

		for (EditableItem* sit : qAsConst(items)) {
			sit->clearHasUnsavedChanges();
		}

		_hasUnsavedChanged = false;
		Q_EMIT unsavedStateChanged(false);
	}
}

void EditableItem::onLoadingDone() {

}
void EditableItem::setReferentItemList(QList<QString> const& referentItems) {
    if (!hasBeenLoadedFromDisk()) {
        _referentItems = QSet<QString>(referentItems.begin(), referentItems.end());
        QString url = getFullRefUrl();
        _referentItems.remove(url); //ensure the item itself is not loaded there
    }
}


bool EditableItem::setEditableItemListUnsorted(EditableItemList const& newList,
                                               EditableItemList & target) {

    QSet<EditableItem*> present;
    QSet<EditableItem*> proposed;
    QSet<EditableItem*> toAdd;
    QSet<EditableItem*> toRemove;

    for (int i = 0; i < target.size(); i++) {
        present.insert(target[i]);
    }

    for (int i = 0; i < newList.size(); i++) {
        proposed.insert(newList[i]);
    }

    for (int i = 0; i < target.size(); i++) {
        if (!proposed.contains(target[i])) {
            toRemove.insert(target[i]);
        }
    }

    for (int i = 0; i < newList.size(); i++) {
        if (!present.contains(newList[i])) {
            toAdd.insert(newList[i]);
        }
    }

    if (toAdd.isEmpty() and toRemove.isEmpty()) {
        return false;
    }

    for (int i = 0; i < target.size(); i++) {
        if (!toRemove.contains(target[i])) {
            continue;
        }
        removeSubItemRef(target[i]);
    }

    for (EditableItem* item : toRemove) {
        removeSubItemRef(item);
        target.removeItem(item);
    }

    for (EditableItem* item : toAdd) {
        insertSubItem(item);
        target.pushBackItem(item);
    }

    return true;
}

QString EditableItem::makeSubItemRefUniq(QString const& subItemRef) const {

    QSet<QString> forbidden = additionalForbiddenReferences();

    forbidden.unite(_usedRef);

    if (!forbidden.contains(subItemRef)) {
		return subItemRef;
	}

	QString model("%1%2");
	model = model.arg(subItemRef);
	QString proposed_ref;

	int i = 1;

	do {
		proposed_ref = model.arg(i);
		i++;
    } while (forbidden.contains(proposed_ref));

	return proposed_ref;

}

void EditableItem::removeSubItemRef(EditableItem* item) {
	_usedRef.remove(item->getRef());
}

EditableItemManager *EditableItem::getManager() const
{
	if (_manager == nullptr) {
		EditableItem* parent = getParentItem();

		if (parent != nullptr) {
			return parent->getManager();
		}
	}

	return _manager;
}

EditableItem *EditableItem::getTopLevelParentItem() const {

	EditableItem* parent = getParentItem();

	if (parent == nullptr) {
		return const_cast<EditableItem *>(this); //in case no parents are present, the top level item is the item
	}

	while (parent->getParentItem() != nullptr) {
		parent = parent->getParentItem();
	}

	return parent;
}
EditableItem *EditableItem::getParentItem() const
{
	return _parentItem;
}

void EditableItem::insertSubItem(EditableItem* item) {

	if (item == nullptr) {
		return;
	}

	if (item->getParentItem() != this) {

		item->setParentItem(this);

    }

    item->changeRef(makeSubItemRefUniq(item->getRef()));

	_usedRef.insert(item->getRef());

	connect(item, &EditableItem::unsavedStateChanged, this, [this] (bool state) {
		if (state == true) newUnsavedChanges();
	});

	connect(item, &EditableItem::refSwap, this, [this] (QString oldRef, QString newRef) {
		_usedRef.remove(oldRef);
		_usedRef.insert(newRef);
	});

}

QList<Aline::EditableItem*> EditableItem::getSubItems() const {

	return QObject::findChildren<Aline::EditableItem*>(QString(), Qt::FindDirectChildrenOnly);

}

EditableItem* EditableItem::getSubItemByRef(QString const& ref) const {
	QList<Aline::EditableItem*> items = getSubItems();

	for (EditableItem* item : items) {
		if (item->getRef() == ref) {
			return item;
		}
	}

	return nullptr;
}

QStringList EditableItem::getSubItemsRefsList() const {
	QList<Aline::EditableItem*> items = getSubItems();

	QStringList lst;
	lst.reserve(items.size());

	for (EditableItem* item : items) {
		lst << item->getRef();
	}

	return lst;
}

QStringList EditableItem::getFileReferencePropertiesName() const {
	return {};
}

void EditableItem::setParentItem(EditableItem* parent) {

	if (_parentItem != nullptr) {
		if (_parentItem != parent) {
			_parentItem = parent;
			setParent(parent);
		}
	}

}

bool EditableItem::hasBeenLoadedFromDisk() const
{
	return _hasBeenLoadedFromDisk;
}
void EditableItem::setupLoadingMode(bool loading) {
    if (!loading == _hasBeenLoadedFromDisk) {
        return;
    }
	_hasBeenLoadedFromDisk = !loading;
    Q_EMIT loadingStateChanged(_hasBeenLoadedFromDisk);
}

bool EditableItem::changeDetectionIsBlocked() const
{
	return _changeDetectionIsBlocked;
}

void EditableItem::blockChangeDetection(bool block_change_detection)
{
	_changeDetectionIsBlocked = block_change_detection;
}

QStringList EditableItem::getLabels() const
{
	return _labels;
}

void EditableItem::setLabels(const QStringList &labels)
{
	if (signalsBlocked()) {
		_labels = labels;
	} else {

		while (!_labels.empty()) {
			QString label = _labels.back();
			_labels.pop_back();
			Q_EMIT labelRemoved(label);
		}

		for (QString const& label : labels) {
			addLabel(label);
		}
	}
}

bool EditableItem::hasLabel(QString const& labelRef) const {
	return _labels.contains(labelRef);
}

bool EditableItem::addLabel(QString const& labelRef) {

	if (!hasLabel(labelRef)) {
		_labels.push_back(labelRef);
		Q_EMIT labelAdded(labelRef);
        Q_EMIT labelsChanged();
		return true;
	}
	return false;

}

bool EditableItem::removeLabel(QString const& labelRef) {

	if (hasLabel(labelRef)) {
		_labels.removeOne(labelRef);
		Q_EMIT labelRemoved(labelRef);
        Q_EMIT labelsChanged();
		return true;
	}
	return false;

}

bool EditableItem::event(QEvent *e) {

	if (e->type() == QEvent::DynamicPropertyChange) {
		newUnsavedChanges();
		return true;
	}

	return QObject::event(e);
}

} // namespace Aline

#include "editableitem.moc"
