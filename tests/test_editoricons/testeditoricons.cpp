#include <QTabBar>
#include <QTabWidget>
#include <QTest>

#include "../../src/view/editor.h"
#include "../../src/view/mainwindow.h"

class TestEditor : public Aline::Editor {
public:
    using Aline::Editor::Editor;

    QString getTypeId() const override { return "TestEditor"; }
    QString getTypeName() const override { return "TestEditor"; }
    QString getEditorNoDuplicateClue() const override { return title(); }
    void saveAction() override {}

    int iconReceivers() const { return receivers(SIGNAL(windowIconChanged(QIcon))); }
};

class TestEditorIcons : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void iconFollowsEditor() {
        Aline::MainWindow window;
        auto* tabs = window.findChild<QTabWidget*>();
        QVERIFY(tabs);

        QPixmap pixmap(16, 16);
        pixmap.fill(Qt::red);
        QIcon red(pixmap);
        pixmap.fill(Qt::blue);
        QIcon blue(pixmap);
        window.setWindowIcon(blue);

        TestEditor first(&window);
        first.setTitle("First");
        first.setWindowIcon(red);
        TestEditor second(&window);
        second.setTitle("Second");
        QVERIFY(window.addEditor(&first));
        QVERIFY(window.addEditor(&second));
        QCOMPARE(tabs->tabIcon(0).cacheKey(), red.cacheKey());
        QVERIFY(tabs->tabIcon(1).isNull());

        tabs->tabBar()->moveTab(0, 1);
        first.setWindowIcon(blue);
        QCOMPARE(tabs->tabIcon(1).cacheKey(), blue.cacheKey());
        QCOMPARE(tabs->tabText(1), first.title());
        QVERIFY(tabs->tabIcon(0).isNull());
        first.setWindowIcon(QIcon());
        QVERIFY(tabs->tabIcon(1).isNull());
    }

    void closingDisconnectsIconChanges() {
        Aline::MainWindow window;
        auto* editor = new TestEditor(&window);
        const int receiversBefore = editor->iconReceivers();
        QVERIFY(window.addEditor(editor));
        window.closeEditor(editor);
        QCOMPARE(editor->iconReceivers(), receiversBefore);

        QVERIFY(window.addEditor(editor));
        int receiversOnRemoval = -1;
        connect(&window, &Aline::MainWindow::editorAboutToBeRemoved, this, [&]() {
            receiversOnRemoval = editor->iconReceivers();
        });
        window.closeEditor(0);
        QCOMPARE(receiversOnRemoval, receiversBefore);
    }
};

QTEST_MAIN(TestEditorIcons)
#include "testeditoricons.moc"
