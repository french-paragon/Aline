#include <QTest>

#include <QObject>

#include "../../src/model/editableitemfactory.h"

#include "../../src/tests/datatransferttestitems.h"
#include "../../src/tests/testeditableitemmanager.h"

#include <DataModelInterface/property.h>
#include <DataModelInterface/synchronization.h>

class TestDataTransfert : public QObject
{
    Q_OBJECT
public:
private Q_SLOTS:
    void initTestCase();

    void testItemDataModelTransfert();

private:

    Aline::Tests::TestEditableItemManager itemManager;

    Aline::Tests::DataTransfertTestItem* item1;
    Aline::Tests::DataTransfertTestItem* item2;
};

void TestDataTransfert::initTestCase() {
    Aline::EditableItemFactoryManager* factoryManager = new Aline::EditableItemFactoryManager(&itemManager);

    factoryManager->installFactory(new Aline::Tests::DataTransfertTestItem::Factory(factoryManager));
    factoryManager->installSubItemFactory(new Aline::Tests::DataTransfertTestSubItem::Factory(factoryManager));

    itemManager.setFactoryManager(factoryManager);

    QString item1Ref;
    itemManager.createItem(Aline::Tests::DataTransfertTestItem::TypeId, "item1", &item1Ref);
    item1 = qobject_cast<Aline::Tests::DataTransfertTestItem*>(itemManager.loadItem(item1Ref));

    QVERIFY(item1 != nullptr);

    QString item2Ref;
    itemManager.createItem(Aline::Tests::DataTransfertTestItem::TypeId, "item2", &item2Ref);
    item2 = qobject_cast<Aline::Tests::DataTransfertTestItem*>(itemManager.loadItem(item2Ref));

    QVERIFY(item2 != nullptr);
}

void TestDataTransfert::testItemDataModelTransfert() {

    item1->clearSubItemList();
    item2->clearSubItemList();

    item1->set_str_list_prop({});
    item2->set_str_list_prop({});

    item1->setScalar_subitem_prop(nullptr);
    item2->setScalar_subitem_prop(nullptr);

    DataModelInterface::PropertySet* propertySet1 = item1->getPropertySet();
    DataModelInterface::PropertySet* propertySet2 = item2->getPropertySet();

    item1->setInt_property(42);
    item1->setStr_property("Foo");

    item2->setInt_property(42);
    item2->setStr_property("Foo");

    QVERIFY(item1->checkItemsAreEquivalent(item2));

    DataModelInterface::ChangeRecorder changeRecorder(propertySet1);
    changeRecorder.setMaxChangesRecorded(10); //buffer should be large enough

    DataModelInterface::ChangeRecorder::CallBack callBack = [propertySet2]
        (DataModelInterface::ChangeRecorder const* recorder,
        DataModelInterface::ChangeRecorder::ChangeRecordInfo const& changeRecordInfos) {
        for (DataModelInterface::ChangeRecord const& changeRecord : changeRecordInfos.redo) {
            changeRecord.apply(propertySet2);
        }
    };

    changeRecorder.registerCallback(callBack);

    item1->setInt_property(69);

    QCOMPARE(item1->int_property(), 69);
    QCOMPARE(item2->int_property(), item1->int_property());

    item1->setStr_property("Bar");

    QCOMPARE(item1->str_property(), "Bar");
    QCOMPARE(item2->str_property(), item1->str_property());

    QVERIFY(item1->checkItemsAreEquivalent(item2));

    QString refSubItem1 = item1->makeSubItemRefUniq("itm1");
    Aline::Tests::DataTransfertTestSubItem* subItem1 = new Aline::Tests::DataTransfertTestSubItem(refSubItem1, item1);

    QCOMPARE(subItem1->float_prop(), 0.0);

    item1->addListSubItem(subItem1);

    constexpr float floatTestVal = 33.27;
    subItem1->setFloat_prop(floatTestVal);
    subItem1->setStr_prop("Fuzz");

    QCOMPARE(item1->items_list_prop().size(), 1);
    QCOMPARE(item2->items_list_prop().size(), 1);

    Aline::EditableItemList lstItem1 = item1->items_list_prop();
    Aline::EditableItemList lstItem2 = item2->items_list_prop();

    Aline::Tests::DataTransfertTestSubItem* subItemFuzz1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem1[0]);
    Aline::Tests::DataTransfertTestSubItem* subItemFuzz2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem2[0]);

    QVERIFY(subItemFuzz1 != nullptr);
    QVERIFY(subItemFuzz2 != nullptr);

    QCOMPARE(subItemFuzz1->str_prop(), "Fuzz");
    QCOMPARE(subItemFuzz2->str_prop(), subItemFuzz1->str_prop());

    subItemFuzz1->setStr_prop("Fuzzy!");

    QCOMPARE(subItemFuzz1->str_prop(), "Fuzzy!");
    QCOMPARE(subItemFuzz2->str_prop(), subItemFuzz1->str_prop());

    subItemFuzz1->setStr_prop("Fuzz");

    QCOMPARE(subItemFuzz1->float_prop(), floatTestVal);
    QCOMPARE(subItemFuzz2->float_prop(), subItemFuzz1->float_prop());

    constexpr float floatPITestVal = M_PI;
    subItem1->setFloat_prop(floatPITestVal);

    QCOMPARE(subItemFuzz1->float_prop(), floatPITestVal);
    QCOMPARE(subItemFuzz2->float_prop(), subItemFuzz1->float_prop());

    QString refSubItem2 = item1->makeSubItemRefUniq("itm2");
    Aline::Tests::DataTransfertTestSubItem* subItem2 = new Aline::Tests::DataTransfertTestSubItem(refSubItem2, item2);

    item1->addListSubItem(subItem2);
    subItem2->setFloat_prop(floatTestVal);
    subItem2->setStr_prop("Bizz");

    QCOMPARE(item1->items_list_prop().size(), 2);
    QCOMPARE(item2->items_list_prop().size(), 2);

    lstItem1 = item1->items_list_prop();
    lstItem2 = item2->items_list_prop();

    subItemFuzz1 = nullptr;
    subItemFuzz2 = nullptr;
    Aline::Tests::DataTransfertTestSubItem* subItemBizz1 = nullptr;
    Aline::Tests::DataTransfertTestSubItem* subItemBizz2 = nullptr;

    //order is not garanteed to be conserved
    for (int i = 0; i < 2; i++) {

        Aline::Tests::DataTransfertTestSubItem* subItem1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem1[i]);
        Aline::Tests::DataTransfertTestSubItem* subItem2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem2[i]);

        QVERIFY(subItem1 != nullptr);
        QVERIFY(subItem2 != nullptr);

        if (subItem1->str_prop() == "Fuzz") {
            subItemFuzz1 = subItem1;
        }

        if (subItem2->str_prop() == "Fuzz") {
            subItemFuzz2 = subItem2;
        }

        if (subItem1->str_prop() == "Bizz") {
            subItemBizz1 = subItem1;
        }

        if (subItem2->str_prop() == "Bizz") {
            subItemBizz2 = subItem2;
        }
    }

    QVERIFY(subItemFuzz1 != nullptr);
    QVERIFY(subItemFuzz2 != nullptr);

    QVERIFY(subItemBizz1 != nullptr);
    QVERIFY(subItemBizz2 != nullptr);

    subItemBizz1->setStr_prop("Bizzy!");

    QCOMPARE(subItemBizz1->str_prop(), "Bizzy!");
    QCOMPARE(subItemBizz2->str_prop(), subItemBizz1->str_prop());

    subItemBizz1->setStr_prop("Bizz");

    item1->removeListSubItem(subItem1);

    QCOMPARE(item2->items_list_prop().size(), 1);
    QCOMPARE(item2->items_list_prop().size(), 1);

    lstItem1 = item1->items_list_prop();
    lstItem2 = item2->items_list_prop();

    subItemBizz1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem1[0]);
    subItemBizz2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(lstItem2[0]);

    QVERIFY(subItemBizz1 != nullptr);
    QVERIFY(subItemBizz2 != nullptr);

    QCOMPARE(subItemBizz1->str_prop(), "Bizz");
    QCOMPARE(subItemBizz2->str_prop(), subItemBizz1->str_prop());

    subItemBizz1->setStr_prop("Bizzy!");

    QCOMPARE(subItemBizz1->str_prop(), "Bizzy!");
    QCOMPARE(subItemBizz2->str_prop(), subItemBizz1->str_prop());

    subItemBizz1->setStr_prop("Bizz");

    item1->removeListSubItem(subItem2);

    QCOMPARE(item2->items_list_prop().size(), 0);
    QCOMPARE(item2->items_list_prop().size(), 0);

    QString refSubItem3 = item1->makeSubItemRefUniq("itm2");
    Aline::Tests::DataTransfertTestSubItem* subItem3 = new Aline::Tests::DataTransfertTestSubItem(refSubItem3, item1);

    item1->addQListSubItem(subItem3);
    subItem3->setFloat_prop(floatTestVal);
    subItem3->setStr_prop("Bizz");

    QCOMPARE(item1->items_qlist_prop().size(), 1);
    QCOMPARE(item2->items_qlist_prop().size(), 1);

    QList<Aline::EditableItem*> qlstItem1 = item1->items_qlist_prop();
    QList<Aline::EditableItem*> qlstItem2 = item2->items_qlist_prop();

    Aline::Tests::DataTransfertTestSubItem* subQItem1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(qlstItem1[0]);
    Aline::Tests::DataTransfertTestSubItem* subQItem2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(qlstItem2[0]);

    QVERIFY(subQItem1 != nullptr);
    QVERIFY(subQItem2 != nullptr);

    QCOMPARE(subQItem2->float_prop(), subQItem1->float_prop());
    QCOMPARE(subQItem2->str_prop(), subQItem1->str_prop());

    item1->removeQListSubItem(subItem3);

    QCOMPARE(item1->items_qlist_prop().size(), 0);
    QCOMPARE(item2->items_qlist_prop().size(), 0);

    QStringList testStrList1 = {"12.45 - 10% &--//\\ç", "%%%///\\\\\\-_+287", "Did you expect just a normal text here?"};

    item1->set_str_list_prop(testStrList1);

    QStringList strLstItem1 = item1->str_list_prop();
    QStringList strLstItem2 = item2->str_list_prop();

    QCOMPARE(strLstItem1.size(), testStrList1.size());
    QCOMPARE(strLstItem2.size(), strLstItem1.size());

    for (int i = 0; i < strLstItem1.size(); i++) {
        QCOMPARE(strLstItem1[i], testStrList1[i]);
        QCOMPARE(strLstItem2[i], strLstItem1[i]);
    }

    QStringList testStrList2 = {"", "Hello world!", "¬$££~~*((()===\\", "\\\\", "", "", "éàü°\"G###\"'''", ""};

    item1->set_str_list_prop(testStrList2);

    strLstItem1 = item1->str_list_prop();
    strLstItem2 = item2->str_list_prop();

    QCOMPARE(strLstItem1.size(), testStrList2.size());
    QCOMPARE(strLstItem2.size(), strLstItem1.size());

    for (int i = 0; i < strLstItem1.size(); i++) {
        QCOMPARE(strLstItem1[i], testStrList2[i]);
        QCOMPARE(strLstItem2[i], strLstItem1[i]);
    }

    QStringList testStrList3 = {};

    item1->set_str_list_prop(testStrList3);

    strLstItem1 = item1->str_list_prop();
    strLstItem2 = item2->str_list_prop();

    QCOMPARE(strLstItem1.size(), 0);
    QCOMPARE(strLstItem2.size(), strLstItem1.size());

    QString ref_scalar_sub_1 = item1->makeSubItemRefUniq("ref_scalar_sub");

    item1->setScalar_subitem_prop(new Aline::Tests::DataTransfertTestSubItem(ref_scalar_sub_1, item1));

    Aline::Tests::DataTransfertTestSubItem* subItemScalar1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(item1->scalar_subitem_prop());
    Aline::Tests::DataTransfertTestSubItem* subItemScalar2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(item2->scalar_subitem_prop());

    QVERIFY(subItemScalar1 != nullptr);
    QVERIFY(subItemScalar1 != subItemScalar2);
    QVERIFY(subItemScalar1->checkItemsAreEquivalent(subItemScalar2));

    QString scalar_subitem_test_str = "Kézako?\\%";
    float scalar_subitem_test_float = 69.27;
    QDate scalar_subitem_test_date(1969,7,20);
    Aline::Tests::DataTransfertTestSubItem::TestEnum scalar_subitem_test_enum = Aline::Tests::DataTransfertTestSubItem::TestEnum::Buzz;

    subItemScalar1->setStr_prop(scalar_subitem_test_str);
    subItemScalar1->setFloat_prop(scalar_subitem_test_float);
    subItemScalar1->setDate_prop(scalar_subitem_test_date);
    subItemScalar1->setEnum_prop(scalar_subitem_test_enum);

    QCOMPARE(subItemScalar1->str_prop(), scalar_subitem_test_str);
    QCOMPARE(subItemScalar1->float_prop(), scalar_subitem_test_float);
    QCOMPARE(subItemScalar1->date_prop(), scalar_subitem_test_date);
    QCOMPARE(subItemScalar1->enum_prop(), scalar_subitem_test_enum);

    QCOMPARE(subItemScalar2->str_prop(), scalar_subitem_test_str);
    QCOMPARE(subItemScalar2->float_prop(), scalar_subitem_test_float);
    QCOMPARE(subItemScalar2->date_prop(), scalar_subitem_test_date);
    QCOMPARE(subItemScalar2->enum_prop(), scalar_subitem_test_enum);

    QString testKey1 = "Foo";
    QString testVal1 = "Bar";
    QString testKey2 = "Fizz";
    QString testVal2 = "Buzz";
    QString testKey3 = "Vortech __ -!~||+1332\\";
    QString testVal3 = "";
    QString testKey4 = "iwi ^W^ ^_^ `_´ uwu UWU";
    QString testVal4 = "   9212678 ";

    subItemScalar1->setMapItem(testKey1, testVal1);
    subItemScalar1->setMapItem(testKey2, testVal2);

    QMap<QString, QString> mapItem2 = subItemScalar2->mappedItems();

    QCOMPARE(mapItem2.size(), 2);
    QVERIFY(mapItem2.contains(testKey1));
    QVERIFY(mapItem2.contains(testKey2));

    subItemScalar1->clearMapItem(testKey2);
    subItemScalar1->setMapItem(testKey3, testVal3);

    mapItem2 = subItemScalar2->mappedItems();

    QCOMPARE(mapItem2.size(), 2);
    QVERIFY(mapItem2.contains(testKey1));
    QVERIFY(mapItem2.contains(testKey3));

    subItemScalar1->setMapItem(testKey4, testVal4);

    mapItem2 = subItemScalar2->mappedItems();

    QCOMPARE(mapItem2.size(), 3);
    QVERIFY(mapItem2.contains(testKey1));
    QVERIFY(mapItem2.contains(testKey3));
    QVERIFY(mapItem2.contains(testKey4));

    QVERIFY(subItemScalar1->checkItemsAreEquivalent(subItemScalar2));

    item1->setScalar_subitem_prop(nullptr);

    subItemScalar1 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(item1->scalar_subitem_prop());
    subItemScalar2 = qobject_cast<Aline::Tests::DataTransfertTestSubItem*>(item2->scalar_subitem_prop());

    QVERIFY(subItemScalar1 == nullptr and subItemScalar2 == nullptr);

}

QTEST_MAIN(TestDataTransfert)
#include "test_data_transfert.moc"
