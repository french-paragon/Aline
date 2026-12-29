#ifndef ALINE_EDITABLEITEM_H
#define ALINE_EDITABLEITEM_H

/*This file is part of the project Aline

Copyright (C) 2022-2026 Paragon <french.paragon@gmail.com>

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

#include <QObject>
#include <QSet>
#include <QVector>

#include "../aline_global.h"

#include <array>

#include <DataModelInterface/property.h>

namespace Aline {

class EditableItemManager;
class EditableItemList;

class ALINE_EXPORT EditableItem : public QObject
{
	Q_OBJECT

	friend class EditableItemManager;

public:

	/*!
	 * \brief The ManagedEditableItemReference class hold and manage a reference to another EditableItem
     *
     * This class is the prefered way to managed external references, as it ensure that a lot of
     * processes related to references maintenance are done correctly.
     *
	 */
	class ManagedEditableItemReference {
	public:

		/*!
		 * \brief ManagedEditableItemReference default constructor for an invalid reference
		 */
		inline ManagedEditableItemReference() :
			_holder(nullptr),
			_ref("")
		{

		}

		/*!
		 * \brief ManagedEditableItemReference constructor for an empty reference
		 * \param item the item that holds the reference
		 */
		inline ManagedEditableItemReference(EditableItem* holder) :
			_holder(holder),
			_ref("")
		{
			if (holder != nullptr) {
				holder->_managedReferences.push_back(this);
			}
		}

		inline ManagedEditableItemReference(ManagedEditableItemReference const& other) :
			_holder(other._holder),
			_ref(other._ref)
		{
			if (_holder != nullptr) {
				_holder->_managedReferences.push_back(this);
			}
		}

		inline ~ManagedEditableItemReference() {
			if (_holder != nullptr) {
				_holder->_managedReferences.removeAll(this);
			}
		}

		ManagedEditableItemReference& operator=(ManagedEditableItemReference const& other);

		inline bool holdReference() const {
			return !_ref.isEmpty();
		}

		inline QString referedItem() const {
			return _ref;
		}

		bool setReference(QString url);
		void clearReference();

	protected:
		EditableItem* _holder;
		QString _ref;

		friend class EditableItem;
	};

	static QString simplifyRef(QString ref);

    static const std::array<int, 14> AllowedPropertiesTypeId;

	static const char* REF_PROP_NAME;
	static const char* TYPE_ID_NAME;

	static const char* CHILDREN_PROP_NAME;

	/*!
	 * \brief EditableItem constructor for item that belongs to a project.
	 * \param ref The ref of the item.
	 * \param parent The parent manager of the item.
     *
     * Parent will be used as QObject parent, unless the editable item is created in a different thread, in which case the qobject parent will be set to nullptr.
     * The object can then be moved to the parent thread, if needed, by the code creating it.
	 *
	 * EditableItems can be root items in a project or subitems for another item. This constructor is for the root items.
	 *
	 * When you subclass EditableItem you can enforce that the subclass has to be used as root item or subitem
	 * by providing only constructors that call the associated constructor of the parent class.
	 */
	explicit EditableItem(QString ref, EditableItemManager *parent = nullptr);

	/*!
	 * \brief EditableItem constructor for item that is a subitem for another item.
	 * \param ref The ref of the item.
     * \param parent The parent item of the item.
     *
     * Parent will be used as QObject parent, unless the editable item is created in a different thread, in which case the qobject parent will be set to nullptr.
     * The object can then be moved to the parent thread, if needed, by the code creating it.
	 *
	 * EditableItems can be root items in a project or subitems for another item. This constructor is for the subitems.
	 *
	 * When you subclass EditableItem you can enforce that the subclass has to be used as root item or subitem
	 * by providing only constructors that call the associated constructor of the parent class.
	 */
	explicit EditableItem(QString ref, EditableItem *parent = nullptr);

    virtual ~EditableItem();

	Q_PROPERTY(QString ref READ getRef WRITE changeRef NOTIFY refChanged)
	Q_PROPERTY(QString parentRef MEMBER _p_ref NOTIFY parentChanged)
	Q_PROPERTY(QString type_id READ getTypeId CONSTANT)
    Q_PROPERTY(QStringList labels READ getLabels WRITE setLabels NOTIFY labelsChanged)

	Q_PROPERTY(Aline::EditableItemManager* manager READ getManager CONSTANT STORED false)

    /*!
     * \brief getPropertySet get the property set associated with the item, used for standard data manipulation (e.g. undo/redo, proxy modification, network sync
     * \return a property set connected to the item
     *
     * In general, it is not assumed that properties can be added/removed from the set without invalidating it,
     * albeit some editable items might support adding properties
     *
     * Default function build its model from the properties defined in the meta object, supporting basic scalar types (string, numbers, bool),
     * as well as basic collections (QStringList), and subobjects (either as EditableItem* properties or EditableItemList properties).
     *
     * The default way to deal with EditableItemList properties, is to copy the list and track all changes across the whole list everytime the change signal is emmited,
     * this is not the most efficient way to proceed so for items which are expected to manage more than a few subitems in their lifetime, creating a custom property set builder is recommanded.
     *
     * In case the EditableItem is more complex, then this function has to be re-implemented in the edtiable item subclass.
     */
    virtual DataModelInterface::PropertySet* getPropertySet();

	/*!
	 * \brief getTypeId allow to get info on the type of the editable item.
	 * \return a type id as a string.
	 */
	virtual QString getTypeId() const = 0;

	/*!
	 * \brief editAsTypeId get the type id this type should be considered as for the purpose of editing.
	 * \return the type the item should be considered as for the purpose of editing, by default getTypeId().
	 *
	 * Some classes of items use inheritance but all fit in a single editor setup for the main class,
	 * or can be edited with one special function to fit them all. This function gives a type id this class
	 * should be considered as for the purpose of editing.
	 */
	virtual QString editAsTypeId() const;

	/*!
	 * \brief getTypeName allow to get the name of the editable item type as a string.
	 * \return the name
	 */
	virtual QString getTypeName() const = 0;

	QString getRef() const;
	QString getFullRefUrl() const;

	virtual bool hasUnsavedChanges() const;
    void newUnsavedChanges();
    inline bool isSingleton() const {
        return _isSingleton;
    }

	/*!
	 * \brief acceptChildrens indicate if the item accept childs or not.
	 * \return true if the item accept children, false otherwise.
	 */
	virtual bool acceptChildrens() const;

	virtual bool autoSave() const;

	virtual QString iconInternalUrl() const = 0;

	EditableItem *getTopLevelParentItem() const;
	EditableItem *getParentItem() const;
	EditableItemManager *getManager() const;

	/*!
	 * \brief insertSubItem tell the item that a subitem has been created.
	 * \param item the item that have been inserted
	 *
	 * The subitems are managed using Qt parent/children system. Most of the time externally instanced subitems will just be used as a storage,
	 * so there's nothing to worry about. But when instanciating some objects one might need to reset some internal subitems.
	 * For those kinds of usage it might be usefull to do a bit more of processing.
	 * Child classes can do so by subclassing this method.
	 *
     * Default implementation ensure the item has the correct parent and register the ref after making it uniq. Call it in your overrides.
	 */
	virtual void insertSubItem(EditableItem* item);
	virtual QList<EditableItem *> getSubItems() const;

	/*!
	 * \brief getSubItemByRef return a specific subitem given its reference.
	 * \param ref the reference of the subitem.
	 * \return the item, or nullptr if no item could be found.
	 *
	 * The default implementation search all subitems extensively.
	 * This can be pretty unnefective, so the function can be overriden to be more effective is subclasses.
	 */
	virtual EditableItem* getSubItemByRef(QString const& ref) const;

	virtual QStringList getSubItemsRefsList() const;
	QString makeSubItemRefUniq(QString const& subItemRef) const;

	/*!
	 * \brief getFileReferencePropertiesName get the name of the properties which refer to a file.
	 * \return the list of names (by default nothing).
	 *
	 * Some managers might want to synchronize files over some network, this list is the list of properties which represent a reference to a file.
	 */
	virtual QStringList getFileReferencePropertiesName() const;

	QStringList getLabels() const;
	/*!
	 * \brief setLabels change all the labels at once
	 * \param labels the labels to set
	 *
	 * this function will first remove all the labels one by one using removeLabel then add the new ones.
	 * This is meant to ensure signals are triggered properly and the item stay in a valid state.
	 * There is an exception, when signals are blocked, it will just replace the list.
	 * Usually this function is meant to be called at initialization, when signals are blocked.
	 */
	void setLabels(const QStringList &labels);

	bool hasLabel(QString const& labelRef) const;
	bool addLabel(QString const& labelRef);
	bool removeLabel(QString const& labelRef);

	virtual bool event(QEvent *e);

	/*!
	 * \brief blockChangeDetection block changes detection, effectivly setting the item in loading mode
	 * \param block_change_detection
	 */
	void blockChangeDetection(bool block_change_detection);

	/*!
	 * \brief managerIsConfiguring indicate if doing changes on the item will trigger an unsaved state or not.
	 * \return true if the item won't become unsaved, false otherwise.
	 *
	 * In standard operational mode, the editableitem will track changes to its properties, subitems, ...
	 * But sometimes, such behavior is imporductive. So the EditableItemManager can disable it by telling the item it's in configuration mode.
	 * Devellopers might want to check this state before changing the unsaved state.
	 */
	bool changeDetectionIsBlocked() const;

	/*!
	 * \brief getHasBeenLoadedFromDisk indicate if the item is loading from the disk or not
	 * \return true if the item is ready to use, false otherwise.
	 *
	 * By default it's false, but the editableitem manager change this behaviour after loading the item.
	 */
	bool hasBeenLoadedFromDisk() const;

	/*!
	 * \brief setupLoadingMode setup the object in loading mode
	 * \param loading if the object is in loading mode
	 *
	 * when an object is in loading mode, it will not notify other objects if it refers them.
	 * Other signals and notifications might be blocked.
	 */
	void setupLoadingMode(bool loading);

	void warnRefering(QString referentItemRef);
	void warnReferentRefChanges(QString referentItemOldRef, QString referentItemRef);
	void warnUnrefering(QString referentItemRef);

	inline QList<QString> listReferents() const {
		return _referentItems.values();
	}

	/*!
	 * \brief listRefering list the items the current item is refering
	 * \return the list of urls
	 *
     * By default this function only return the references stored using ManagedEditableItemReferences.
     * If you are manually managing references to some items, you need to override this function.
	 *
     * !If you forget to override this function while manually managing referes to some items, the changeref function will fail!.
	 */
	virtual QList<QString> listRefering() const;

    /*!
     * \brief substituteReferedItem substitute an old item in any item refering it by a new item
     * \param newItemRef the item to point to
     * \param oldItemRef the old item
     *
     * this function is meant to be used when an item needs to be replaced in a project by a different item,
     * e.g. when recreating an item with a different class
     *
     * Note: this function will not replace the references of any item pointing to a subitem of the old
     * item. Any action implementing the substitution needs to recursively change the references if
     * required.
     *
     * If a substitution cannot be done, then the behavior is undefined. The user is advised to
     * call canReferedItemBeSubstituted to check if the substitution can be done beforehand.
     *
     * default implementation will just warn the old item that the item is not referencing it any more,
     * will call warnReferedRefChanges and update the dynamic references to substitute the url and
     * will warn the new item that it is being refered.
     *
     * \see canReferedItemBeSubstituted
     */
    virtual void substituteReferedItem(QString const& newItemRef, QString const& oldItemRef);
    /*!
     * \brief canReferedItemBeSubstituted check if a refered item can be swapped with a different one.
     * \param newItemRef the reference of the new item
     * \param oldItemRef the reference of the old item
     * \return true if substitution is deemed acceptable, false otherwise.
     *
     * Default implementation return true if newItemRef and oldItemRef have the same type
     */
    virtual bool canReferedItemBeSubstituted(QString const& newItemRef, QString const& oldItemRef);

Q_SIGNALS:

	void parentChanged(QString newRef);

    void loadingStateChanged(bool hasBeenLoadedFromDisk);

	void visibleStateChanged(QString ref);

	void refSwap(QString oldRef, QString newRef);
	void refChanged(QString newRef);
	void unsavedStateChanged(bool saveState);

	void labelAdded(QString const& label);
	void labelRemoved(QString const& label);

    void labelsChanged();

public Q_SLOTS:

	virtual void suppress();

	virtual bool save();

	virtual void changeRef(QString const& newRef);

protected:

    /*!
     * \brief additionalForbiddenReferences gives some refs that a subitem cannot freely take
     *
     * making a unique reference for an item require to know the references of existing items.
     * In theory, the set of used references is maintained by the item, but for certain critical parts of the software
     * some might want to run some test, ensuring the the correct references are properly loaded in the set of used references.
     *
     * By default, this function return an empty set, it can be re-implemented into sub items that require it.
     */
    virtual QSet<QString> additionalForbiddenReferences() const;

	/*!
	 * \brief treatParentRefChange is called by a parent editable item to let subitem warn referents about their changes in url.
	 * \param oldParentUrl the old url of the parent
	 * \param newParentUrl the new url of the parent
	 */
	void treatParentRefChange(QString oldParentUrl, QString newParentUrl);

	/*!
	 * \brief warnReferedRefChanges warn an item refering another item that this other item is about to change ref.
	 * \param oldRef The old url ref of the refered item.
	 * \param newRef The new url ref of the refered item.
	 * By default, editableItem don't refer to other items, so this function do nothing.
	 * A subclass of editable item which refer to other items needs to reimplement this function to be warned about references changes.
	 */
	virtual void warnReferedRefChanges(QString oldRef, QString newRef);
	void updateDynamicReferences(QString oldRef, QString newRef);

	/*!
	 * \brief warnReferedRemoved warn an item refering another item that this other item is about to be supressed from the project.
	 * \param ref The reference of the item.
	 *
	 * By default, editableItem don't refer to other items, so this function do nothing.
	 * A subclass of editable item which refer to other items needs to reimplement this function to be warned about its refered items being deleted^.
	 */
	virtual void warnReferedRemoved(QString ref);

	void onVisibleStateChanged();

	void clearHasUnsavedChanges();

	/*!
	 * \brief onLoadingDone is an event handler called when the loading of an object is done.
	 *
	 * Default implementation does nothing.
	 *
	 * It is recommended to not try to load other items in this handler, to avoid complicated inter-dependancies in the loading chain.
	 */
	virtual void onLoadingDone();

    /*!
     * \brief setReferentItemList set the list of referent items (under proper conditions)
     * \param referentItems the item list to set
     *
     * This function allow to manually set the list of referent items. It is usefull for example when
     * copying the data from one class to a different one (to change the class of an item without changing
     * the relation structures in the project).
     *
     * Note that this function works only in loading mode. You need to ensure that
     * the reference of the new object will match the reference of the old object so that external refering
     * items are not left in an invalid state.
     */
    void setReferentItemList(QList<QString> const& referentItems);

    /*!
     * \brief setEditableItemListUnsorted set a target list to match an old list, without conserving the order
     * \param newList the list the target should be set to
     * \param target the target list
     * \return true if anything changed, false otherwise.
     *
     * This function only remove the items not present in the new list, and add the new ones to the target
     * so that existing item are not notified as being removed and added back in any model associated to the list.
     *
     * The drawback is that the order of the items is not garanteed to stay the same.
     *
     * The function assume that the items in the list are subitems of the current item,
     * removed items will be removed from the item, and new items will be added accordingly.
     */
    bool setEditableItemListUnsorted(EditableItemList const& newList,
                                     EditableItemList & target);

    /*!
     * \brief connectGenericQPropertyToPropertySet generic function to connect a property of the item to a
     * \param srcItem the item to sync with the properties set
     * \param propDescr the metaproperty describing the property
     * \param propSet the properties set to sync with the item
     * \return true if no error has been detected, false otherwise
     *
     * This methods tries to be as generic as possible, but will do some simplifications:
     * QStringLists are encoded to a single string
     * EditableItemLists are set as a block, as the QMetaProperty contains no informations about how to add/delete individual items.
     * The ordering of EditableItemLists is not garanteed to be sync/conserved, as they are represented as PropertySets.
     * QVariantMaps properties are assumed to have all their parameters be strings.
     * ...
     *
     * Use this function carefully for complex models,
     */
    static bool connectGenericQPropertyToPropertySet(Aline::EditableItem* srcItem, QMetaProperty const& propDescr, DataModelInterface::PropertySet* propSet);

	QString _ref;

	QString _p_ref;

	bool _hasUnsavedChanged;

	QSet<QString> _usedRef;

	/*!
	 * \brief removeSubItemRef clear a subitem ref from the list of used ref
	 * \param item the item which ref should be removed
	 *
	 * call this function when you remove a subitem from the item.
	 */
	void removeSubItemRef(EditableItem* item);

private:

    static int registrationCodes;

	void setParentItem(EditableItem* parent);

	EditableItemManager* _manager;
	EditableItem* _parentItem;

    DataModelInterface::PropertySet* _property_set;

	QStringList _labels;

	bool _changeDetectionIsBlocked;
	bool _hasBeenLoadedFromDisk;

	/*!
	 * \brief _referentItems Items may refer to other item. They have to warn them that they are refered, so that refered items can forward ref changes to referent items.
	 */
	QSet<QString> _referentItems;
	/*!
	 * \brief _managedReferences are automatically registered to be updated in case the corresponding item change.
	 */
	QVector<ManagedEditableItemReference*> _managedReferences;

    bool _isSingleton;

};

} // namespace Aline

Q_DECLARE_METATYPE(Aline::EditableItem*)
Q_DECLARE_METATYPE(QList<Aline::EditableItem*>)

#endif // ALINE_EDITABLEITEM_H
