/*This file is part of the project Aline

Copyright (C) 2022-2027 Paragon <french.paragon@gmail.com>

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

#include "labelstree.h"

#include "label.h"
#include "model/editableitemmanager.h"

#include "control/app.h"

#include "./autolabelappinterface.h"

#include <DataModelInterface/property.h>

#include <QIcon>
#include <QMimeData>

namespace Aline {

const char* LabelsTree::LabelRefMimeType = "text/itemlabelref";

LabelsTree::LabelsTree(EditableItemManager *parent) :
	QAbstractItemModel(parent),
	_parentManager(parent),
    _activeLabel(nullptr),
    _propertySet(nullptr)
{

	App* app = App::getAppInstance();

	if (app != nullptr) {
		AutoLabelAppInterface* autoLabelInterface =
		app->castedSpecialInterface<AutoLabelAppInterface>(AutoLabelAppInterface::AutoLabelAppInterfaceCode);

		if (autoLabelInterface != nullptr) {
			autoLabelInterface->setupAutoLabelsInTree(this, parent);
		}
	}

}
LabelsTree::~LabelsTree() {
    if (_propertySet != nullptr) {
        delete _propertySet;
    }
}

QModelIndex LabelsTree::index(int row, int column, const QModelIndex &parent) const {

	if (parent == QModelIndex()) {
		if (column == 0 && row < _labels.size()) {
			return createIndex(row, column, _labels.at(row));
		} else if (column == 0 && row-_labels.size() < _auto_labels.size()) {
			return createIndex(row, column, _auto_labels.at(row-_labels.size()));
		}
	} else {
		Label* parentLabel = (Label*) parent.internalPointer();

		if (column == 0 && row < parentLabel->subLabels().size()) {
			return createIndex(row, column, parentLabel->subLabels().at(row));
		}
	}

	return QModelIndex();

}

QModelIndex LabelsTree::parent(const QModelIndex &index) const {

	if (index == QModelIndex()) {
		return QModelIndex();
	}

	Label* label = (Label*) index.internalPointer();

	Label* parentLabel = label->parentLabel();

	if (parentLabel == nullptr) {
		return QModelIndex();
	}

	Label* parentParent = parentLabel->parentLabel();

	int col = 0;
	int row = -1;

	if (parentParent == nullptr) {
		row = _labels.indexOf(parentLabel);
		if (row < 0) {
			row = _auto_labels.indexOf(parentLabel) + _labels.size();
		}
	} else {
		row = parentParent->children().indexOf(parentLabel);
	}

	if (row < 0) {
		return QModelIndex();
	}

	return createIndex(row, col, parentLabel);

}

int LabelsTree::rowCount(const QModelIndex &parent) const {

	if (parent == QModelIndex()) {
		return _labels.size() + _auto_labels.size();
	}

	Label* label = (Label*) parent.internalPointer();

	if (label != nullptr) {
        return label->subLabels().size();
	}

	return 0;

}

int LabelsTree::columnCount(const QModelIndex &parent) const {

	Q_UNUSED(parent);

	return 1;
}

Label* LabelsTree::labelFromIndex(QModelIndex const& idx) {
	if (!idx.isValid()) {
		return nullptr;
	}

	return (Label*) idx.internalPointer();
}

Qt::ItemFlags LabelsTree::flags(const QModelIndex &index) const {

	if (index != QModelIndex()) {

		Label* label = (Label*) index.internalPointer();
		Qt::ItemFlags flags = QAbstractItemModel::flags(index);

		if (!label->isAutoLabel()) {
			flags = Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled |  flags;
		}

		return flags;
	}

	return QAbstractItemModel::flags(index);

}

QVariant LabelsTree::headerData(int section, Qt::Orientation orientation, int role) const {

	Q_UNUSED(section);
	Q_UNUSED(orientation);

	if (role == Qt::DisplayRole) {
		return "";
	}

	return QVariant();

}

QVariant LabelsTree::data(const QModelIndex &index, int role) const {

	Label* label = (Label*) index.internalPointer();

	switch (role) {

	case Qt::DisplayRole :
	case Qt::EditRole :

		return label->objectName();

	case LabelRefRole :

		return label->getRef();

	case LabelItemsRefsRole : {

		QVector<QString> refs = label->itemsRefs();

		if (refs.empty()) {
			return QVariant();
		}

		return QVariant(QStringList::fromVector(refs));
	}

	case Qt::DecorationRole : //icon

		if (label->isAutoLabel()) {
			return QIcon(":/icons/icons/label_auto.svg");
		}

		return QIcon(":/icons/icons/label_simple.svg");

	default:
		return QVariant();

	}

	return QVariant();

}

bool LabelsTree::setData(const QModelIndex &index, const QVariant &value, int role) {

	Label* label = (Label*) index.internalPointer();

	switch (role) {

	case Qt::EditRole :

		label->setObjectName(value.toString());

		Q_EMIT dataChanged(index, index, {Qt::DisplayRole});

		return true;

	case MarkLabelForItem:
	{
		QString itemRef = value.toString();

        Aline::EditableItem* item = _parentManager->loadItemByUrl(itemRef);

		if (item != nullptr) {
			label->markItem(item);
		}

		Q_EMIT dataChanged(index, index, {Qt::CheckStateRole});

		return true;

	}
		break;

	case UnmarkLabelForItem:
	{
		QString itemRef = value.toString();

        Aline::EditableItem* item = _parentManager->loadItemByUrl(itemRef);

		if (item != nullptr) {
			label->unmarkItem(item);
		}

		Q_EMIT dataChanged(index, index, {Qt::CheckStateRole});

		return true;

	}
		break;

	default:
		return false;

	}

	return false;
}

QStringList LabelsTree::mimeTypes() const {

	QStringList mimes;
	mimes << EditableItemManager::RefMimeType;
	mimes << LabelRefMimeType;

	return mimes;

}

QMimeData* LabelsTree::mimeData(const QModelIndexList &indexes) const {
	QMimeData *mimeData = new QMimeData();
	QByteArray encodedData;

	QDataStream stream(&encodedData, QIODevice::WriteOnly);

	for (QModelIndex index : indexes) {
		if (index.isValid()) {
			QString text = data(index, LabelRefRole).toString();
			stream << text;
		}
	}

	mimeData->setData(LabelRefMimeType, encodedData);
	return mimeData;
}

bool LabelsTree::dropMimeData(const QMimeData *data,
							  Qt::DropAction action,
							  int row,
							  int column,
							  const QModelIndex &parent) {

	if (action == Qt::IgnoreAction) {
		return true;
	}

	if (action != Qt::LinkAction && action != Qt::CopyAction) {
		return false;
	}

	if (!data->hasFormat(EditableItemManager::RefMimeType) && !data->hasFormat(LabelRefMimeType)) { //only accept refs to editableitems.
		return false;
	}

	if (data->hasFormat(EditableItemManager::RefMimeType)) {

		QModelIndex target = index(row, column, parent);

		if (row == -1) {
			target = parent;
		}

		if (!target.isValid()) {
			return false;
		}

		QByteArray encodedData = data->data(EditableItemManager::RefMimeType);
		QDataStream stream(&encodedData, QIODevice::ReadOnly);
		QStringList newItems;
		int rows = 0;

		while (!stream.atEnd()) {
			QString text;
			stream >> text;
			newItems << text;
			++rows;
		}

		Label* label = reinterpret_cast<Label*> (target.internalPointer());

		if (label == nullptr) {
			return false;
		}

		for (QString const& ref : qAsConst(newItems)) {

			if (label->itemsRefs().contains(ref)) {
				continue;
			}

			Aline::EditableItem* item = _parentManager->loadItem(ref);

			if (item != nullptr) {
				label->markItem(item);
			}
		}

		return true;

	}

	if (data->hasFormat(LabelRefMimeType)) {

		QByteArray encodedData = data->data(LabelRefMimeType);
		QDataStream stream(&encodedData, QIODevice::ReadOnly);
		QStringList movedItems;
		int rows = 0;

		while (!stream.atEnd()) {
			QString text;
			stream >> text;
			movedItems << text;
			++rows;
		}

		return moveRefsToParent(movedItems, parent);
	}

	return false;

}

Qt::DropActions LabelsTree::supportedDropActions() const {
	return Qt::LinkAction | Qt::CopyAction;
}

bool LabelsTree::insertRows(int prow, int count, const QModelIndex &parent) {

	if (parent != QModelIndex()) {

		Label* pLabel = (Label*) parent.internalPointer();

		if (pLabel->isAutoLabel()) { // do not insert sublabels for an auto label
			return false;
		}

	}

	int row = std::min(prow, _labels.size());

	if (row < 0) {
		return false;
	}

	beginInsertRows(parent, row, row+count-1);

	if (parent == QModelIndex()) {
		_labels.insert(row, count, nullptr);

		for (int i = row; i < row + count; i++) {
			_labels[i] = new Label(this);

            QString ref = "l";

            int delta = 1;
            while (_labelsRefs.contains(ref)) {
                ref = QString("l%1").arg(delta);
                delta++;
            }

            _labels[i]->setRef(ref);
            ref = _labels[i]->getRef();
            _labelsRefs.insert(ref);

			connect(_labels[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			connect(_labels[i], &Label::gettedRef, this, &LabelsTree::registerRef);
		}
	} else {

		Label* pLabel = (Label*) parent.internalPointer();

		pLabel->insertNewLabels(row, count);

		for (int i = row; i < row + count; i++) {
			connect(pLabel->subLabels()[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			connect(pLabel->subLabels()[i], &Label::gettedRef, this, &LabelsTree::registerRef);
		}

	}

	endInsertRows();

	return true;

}

bool LabelsTree::insertRows(int prow, QVector<Label*> const& labels, const QModelIndex &parent) {

	int row = std::max(prow, _labels.size());

	QStringList insertedRefs;

	for (Label* l : labels) {
		QStringList refs = l->refAndSubRefs();

		for (QString const& ref : qAsConst(refs)) {

			if (_labelsRefs.contains(ref)) {
                Label* alt = findLabelByRef(ref);
                if (alt != nullptr) {
                    return false; //can't insert labels with redundant references.
                }
                //else the ref has been added by setref, but the label has yet to be inserted...
			}
		}

		insertedRefs << refs;
	}

	int count = labels.size();

	beginInsertRows(parent, row, row+count-1);

	if (parent == QModelIndex()) {
		_labels.insert(row, count, nullptr);

		for (int i = row; i < row + count; i++) {
            _labels[i] = labels[i-row];

            QString ref = _labels[i]->getRef();
            _labelsRefs.insert(ref);

			connect(_labels[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			connect(_labels[i], &Label::gettedRef, this, &LabelsTree::registerRef);
		}
	} else {

		Label* pLabel = (Label*) parent.internalPointer();

		pLabel->insertSubLabels(row, labels);

		for (int i = row; i < row + count; i++) {
			connect(pLabel->subLabels()[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			connect(pLabel->subLabels()[i], &Label::gettedRef, this, &LabelsTree::registerRef);
		}

	}

	insertRefs(insertedRefs);

	endInsertRows();

	return true;
}

bool LabelsTree::removeRows(int row, int count, const QModelIndex &parent) {

	if (row > _labels.size()) {
		return false;
	}

	beginRemoveRows(parent, row, row+count-1);

	QStringList removedRefs;

	if (parent == QModelIndex()) {

		for (int i = row; i < row + count; i++) {

			removedRefs << _labels[i]->refAndSubRefs();

			disconnect(_labels[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			disconnect(_labels[i], &Label::gettedRef, this, &LabelsTree::registerRef);

			_labels[i]->deleteLater();
		}

		_labels.remove(row, count);

	} else {

		Label* pLabel = (Label*) parent.internalPointer();

		for (int i = row; i < row + count; i++) {

			removedRefs << pLabel->subLabels()[i]->refAndSubRefs();

			disconnect(pLabel->subLabels()[i], &Label::refChanged, this, &LabelsTree::exchangeRef);
			disconnect(pLabel->subLabels()[i], &Label::gettedRef, this, &LabelsTree::registerRef);
		}

		pLabel->removeLabels(row, count);

	}

	removeRefs(removedRefs);

	endRemoveRows();
    _removeIndicator.clear();

	return true;

}


bool LabelsTree::makeRefUniq(QString & ref) const {

	if (!_labelsRefs.contains(ref)) {
		return true;
	}

	int i = 1;

	while(_labelsRefs.contains(QString("%1_%2").arg(ref).arg(i))) {
		i++;

		if (i <= 0) {
			return false; //impossible to make the ref uniq.
		}
	}

	ref = QString("%1_%2").arg(ref).arg(i);

	return true;

}

void LabelsTree::registerRef(QString ref) {
	_labelsRefs.insert(ref);
}

void LabelsTree::exchangeRef(QString oldRef, QString newRef) {
	_labelsRefs.remove(oldRef);
	_labelsRefs.insert(newRef);
}

void LabelsTree::removeRefs(const QStringList &refs) {

	for (QString const& ref : refs) {
		_labelsRefs.remove(ref);
	}

}

void LabelsTree::insertRefs(const QStringList &refs) {

	for (QString const& ref : refs) {
		_labelsRefs.insert(ref);
	}

}

int LabelsTree::getRowFromLabel(Label* label) {

	if (label == nullptr) {
		return -1;
	}

	if (label->parentLabel() == nullptr) {
		int row = _labels.indexOf(label);
		if (row < 0) {
			row = _auto_labels.indexOf(label) + _labels.size();
		}
		return row;
	}

	return label->parentLabel()->subLabels().indexOf(label);

}
bool LabelsTree::moveRefsToParent(QStringList refs, QModelIndex const& parent) {

	QSet<QString> parentHierarchy;

	QModelIndex next = parent;

	while (next.isValid()) {
		parentHierarchy.insert(next.data(LabelRefRole).toString());
		next = next.parent();
	}

	for(QString const& ref : qAsConst(refs)) {
		if (parentHierarchy.contains(ref)) {
			return false; //can't move one of the label as the target is a direct descendant of the ref to move.
		}
	}

	for(QString const& ref : qAsConst(refs)) {
		moveRefToParent(ref, parent);
	}

	return true;

}

bool LabelsTree::moveRefToParent(QString ref, QModelIndex const& parent) {

	Label* label = findLabelByRef(ref);
	Label* oldParentLabel = label->parentLabel();

	int sourceRow = (oldParentLabel != nullptr) ? oldParentLabel->subLabels().indexOf(label) : _labels.indexOf(label);

	if (sourceRow < 0) {
		return false;
	}

	if (parent.isValid()) {
		Label* newParentLabel = reinterpret_cast<Label*>(parent.internalPointer());
		if (oldParentLabel == newParentLabel ) {
			return true; //label's parent is already the correct one.
		}

		int oldParentRow = getRowFromLabel(oldParentLabel);

		if (oldParentRow < 0) {
			return false;
		}

		QModelIndex oldParentIndex = createIndex(oldParentRow, 0, oldParentLabel);

		if (newParentLabel != nullptr) {

			beginMoveRows(oldParentIndex, sourceRow, sourceRow, parent, rowCount(parent));

			oldParentLabel->removeChild(label);
			newParentLabel->addChild(label);

			endMoveRows();

			return true;

		}

		beginMoveRows(oldParentIndex, sourceRow, sourceRow, QModelIndex(), rowCount());

		oldParentLabel->removeChild(label);
		label->setParentLabel(nullptr);
		label->setParent(this);
		_labels.push_back(label);

		endMoveRows();

		return true;
	}

	if (parent == QModelIndex()) {
		return true; //label's parent is already the correct one.
	}

	beginMoveRows(QModelIndex(), sourceRow, sourceRow, parent, rowCount(parent));

	_labels.removeOne(label);

	Label* newParentLabel = reinterpret_cast<Label*>(parent.internalPointer());
	newParentLabel->addChild(label);

	endMoveRows();

	return true;
}

Label* LabelsTree::findLabelByRef(QString const& ref, Label *parentLabel) {

	QVector<Label*> const* searchSpace;

	if (parentLabel == nullptr) {
		searchSpace = &_labels;
	} else {
		searchSpace = &parentLabel->subLabels();
	}

	for (Label* l : qAsConst(*searchSpace)) {
		if (l->getRef() == ref) {
			return l;
		}

		Label* located = findLabelByRef(ref, l);

		if (located != nullptr) {
			return located;
		}
	}

	if (parentLabel == nullptr) {
		for (Label* l : qAsConst(_auto_labels)) {
			if (l->getRef() == ref) {
				return l;
			}

			Label* located = findLabelByRef(ref, l);

			if (located != nullptr) {
				return located;
			}
		}
	}

	return nullptr;

}
Label* LabelsTree::findRootLabelByRef(QString const& ref, bool includeAutoLabels) {

    for (Label* label : _labels) {
        if (label == nullptr) {
            continue;
        }
        if (label->getRef() == ref) {
            return label;
        }
    }

    if (!includeAutoLabels) {
        return nullptr;
    }

    for (Label* label : _auto_labels) {
        if (label == nullptr) {
            continue;
        }
        if (label->getRef() == ref) {
            return label;
        }
    }

    return nullptr;
}

EditableItemManager *LabelsTree::parentManager() const
{
	return _parentManager;
}

void LabelsTree::setActiveLabel(QModelIndex const& activeLabelIndex) {

	Label* newLabel = nullptr;

	if (activeLabelIndex.model() == static_cast<QAbstractItemModel*>(this)) {

		void* data = activeLabelIndex.internalPointer();

		newLabel = (Label*) data;

	} else if (!activeLabelIndex.isValid()) {

		newLabel = nullptr;

	}

	if (_activeLabel != nullptr && newLabel != nullptr && newLabel != _activeLabel) {
		disconnect(_activeLabel, &Label::itemRefAdded, this, &LabelsTree::activeLabelFilterExtend);
		disconnect(_activeLabel, &Label::itemRefRemoved, this, &LabelsTree::activeLabelFilterReduce);
	}

	if (newLabel != nullptr && newLabel != _activeLabel) {
		connect(newLabel, &Label::itemRefAdded, this, &LabelsTree::activeLabelFilterExtend);
		connect(newLabel, &Label::itemRefRemoved, this, &LabelsTree::activeLabelFilterReduce);
		_activeLabel = newLabel;
		Q_EMIT activeLabelFilterChanged(QStringList::fromVector(_activeLabel->itemsRefs()));
	}


}
Label* LabelsTree::activeLabel() {
	return _activeLabel;
}

QStringList LabelsTree::activeLabelFilter() const {

	if (_activeLabel == nullptr) {
		return QStringList();
	}

	return QStringList::fromVector(_activeLabel->itemsRefs());
}

void LabelsTree::addLabelToPropertySet(DataModelInterface::PropertySet* propSet, Label* label) {

    if (label == nullptr) {
        return;
    }

    std::string ref = label->getRef().toStdString();

    if (propSet->contains(ref)) {
        return;
    }

    DataModelInterface::PropertySet* labelSet = new DataModelInterface::PropertySet();

    DataModelInterface::Property<std::string>* name_prop = new DataModelInterface::Property<std::string>(labelSet);

    std::string name_val = label->objectName().toStdString();
    name_prop->setData(name_val);

    name_prop->connect<std::string>([label] (std::string const& data) {
        label->setObjectName(QString::fromStdString(data));
    });

    label->connect(label, &QObject::objectNameChanged, label, [label, name_prop] (QString const& name) {
        name_prop->set(name.toStdString());
    });

    labelSet->addBlock("name", name_prop);

    DataModelInterface::Property<std::string>* itemsref_prop = new DataModelInterface::Property<std::string>(labelSet);

    QStringList itemsRefs = label->itemsRefs().toList();

    std::string itemrefs_val = itemsRefs.join(";").toStdString();
    itemsref_prop->setData(itemrefs_val);

    itemsref_prop->connect<std::string>([label] (std::string const& data) {
        label->setObjectName(QString::fromStdString(data));
    });

    label->connect(label, &Label::itemsRefsChanged, label, [label, itemsref_prop] () {
        QStringList itemsRefs = label->itemsRefs().toList();

        std::string itemrefs_val = itemsRefs.join(";").toStdString();
        itemsref_prop->setData(itemrefs_val);
    });

    labelSet->addBlock("itemsrefs", itemsref_prop);


    DataModelInterface::PropertySet* childSet = new DataModelInterface::PropertySet(labelSet);

    labelSet->addBlock("childrens", childSet);

    QVector<Label*> const& sublabels = label->subLabels();

    for (Label* label : sublabels) {
        addLabelToPropertySet(childSet, label);
    }

    connect(label, &Label::subLabelAdded, label, [label, childSet] (QString const& ref) {
        Label* subLabel = label->subLabelByRef(ref);

        if (subLabel == nullptr) {
            return;
        }

        addLabelToPropertySet(childSet, subLabel);
    });

    connect(label, &Label::subLabelAboutToBeRemoved, label, [label, childSet] (QString const& ref) {

        childSet->clearBlock(ref.toStdString());
    });

    childSet->connectPropertyClearWatcher([label, childSet] (DataModelInterface::PropertySet::Url const& url,
                                                           DataModelInterface::DataStructureBlock const* block) {

        if (url.size() != 1) {
            return;
        }

        QString ref = QString::fromStdString(url[0]);

        Label* subLabel = label->subLabelByRef(ref);

        if (subLabel == nullptr) {
            return;
        }

        label->removeChild(subLabel);

    });

    childSet->setSubSetConstructorHook([label, childSet] (std::string const& key, std::string const& typeInfos) -> DataModelInterface::PropertySet* {

        QString qkey = QString::fromStdString(key);
        Label* subLabel = label->subLabelByRef(qkey);

        if (subLabel == nullptr) {
            subLabel = new Label(label);
            subLabel->setRef(qkey);
            subLabel->setObjectName("");
            label->insertSubLabels(label->nSubLabels(), {subLabel});
        }

        addLabelToPropertySet(childSet, subLabel); //in doubt, worst case it does nothing
        DataModelInterface::DataStructureBlock* block = childSet->block(key);
        if (block != nullptr) {
            if (block->dataStructureKind() == DataModelInterface::DataStructureBlock::Set) {
                DataModelInterface::PropertySet* propSet = static_cast<DataModelInterface::PropertySet*>(block);
                return propSet;
            }
        }

        return nullptr;

    });

    propSet->addBlock(ref, labelSet);

}

DataModelInterface::PropertySet* LabelsTree::getPropertySet() {

    if (_propertySet == nullptr) {
        _propertySet = new DataModelInterface::PropertySet();

        for (Label* label : _labels) {
            addLabelToPropertySet(_propertySet, label);
        }

        connect(this, &QAbstractItemModel::rowsInserted, this, [this] (const QModelIndex &parent, int first, int last) {

            if (parent != QModelIndex()) {
                return;
            }

            for (int i = first; i <= last; i++) {
                Label* subLabel = _labels[i];

                if (subLabel == nullptr) {
                    continue;
                }

                addLabelToPropertySet(_propertySet, subLabel);
            }
        });

        connect(this, &QAbstractItemModel::rowsAboutToBeRemoved, this, [this] (const QModelIndex &parent, int first, int last) {

            if (parent != QModelIndex()) {
                return;
            }

            for (int i = first; i <= last; i++) {

                if (_labels[i] == nullptr) {
                    continue;
                }

                QString ref = _labels[i]->getRef();
                _removeIndicator.insert(ref);
                _propertySet->clearBlock(ref.toStdString());
                _removeIndicator.remove(ref);
            }
        });

        _propertySet->connectPropertyClearWatcher([this] (DataModelInterface::PropertySet::Url const& url,
                                                         DataModelInterface::DataStructureBlock const* block) {

            if (url.size() != 1) {
                return;
            }

            QString ref = QString::fromStdString(url[0]);

            if (_removeIndicator.contains(ref)) {
                return; //the label is already being removed from the tree.
            }

            Label* subLabel = findRootLabelByRef(ref);

            if (subLabel == nullptr) {
                return;
            }

            int row = _labels.indexOf(subLabel);

            if (row < 0 or row >= _labels.size()) {
                return;
            }

            removeRows(row, 1);

        });

        _propertySet->setSubSetConstructorHook([this] (std::string const& key, std::string const& typeInfos) -> DataModelInterface::PropertySet* {

            QString qkey = QString::fromStdString(key);
            Label* subLabel = findRootLabelByRef(qkey);

            if (subLabel == nullptr) {
                subLabel = new Label(this);
                subLabel->setRef(qkey);
                subLabel->setObjectName("");

                insertRows(_labels.size(), {subLabel});
            }

            addLabelToPropertySet(_propertySet, subLabel); //in doubt, worst case it does nothing
            DataModelInterface::DataStructureBlock* block = _propertySet->block(key);
            if (block != nullptr) {
                if (block->dataStructureKind() == DataModelInterface::DataStructureBlock::Set) {
                    DataModelInterface::PropertySet* propSet = static_cast<DataModelInterface::PropertySet*>(block);
                    return propSet;
                }
            }

            return nullptr;

        });
    }

    return _propertySet;
}

} // namespace Aline
