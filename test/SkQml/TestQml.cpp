//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of the tests for Sky kit.

    - GNU Lesser General Public License Usage:
    This file may be used under the terms of the GNU Lesser General Public License version 3 as
    published by the Free Software Foundation and appearing in the LICENSE.md file included in the
    packaging of this file. Please review the following information to ensure the GNU Lesser
    General Public License requirements will be met: https://www.gnu.org/licenses/lgpl.html.

    - Private License Usage:
    Sky kit licensees holding valid private licenses may use this file in accordance with the
    private license agreement provided with the Software or, alternatively, in accordance with the
    terms contained in written agreement between you and Sky kit authors. For further information
    contact us at contact@omega.gg.
*/
//=================================================================================================

#include "TestQml.h"

// Qt includes
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QRegularExpression>

// Sk includes
#include <WAbstractBackend>
#include <WBackendSubtitle>
#include <WControllerApplication>
#include <WControllerDeclarative>
#include <WControllerFile>
#include <WControllerNetwork>
#include <WControllerPlaylist>
#include <WDeclarativeAnimated>
#include <WDeclarativeBarcode>
#include <WDeclarativeBorderImage>
#include <WDeclarativeBorders>
#include <WDeclarativeContextualPage>
#include <WDeclarativeImage>
#include <WDeclarativeImageSvg>
#include <WDeclarativeListView>
#include <WDeclarativeMouseArea>
#include <WDeclarativeMouseWatcher>
#include <WDeclarativePlayer>
#include <WDeclarativeScanner>
#include <WDeclarativeScannerHover>
#include <WDeclarativeTextSvg>
#include <WImageFilterColor>
#include <WImageFilterMask>
#include <WModelCompletionGoogle>
#include <WModelContextual>
#include <WModelRange>
#include <WModelTabs>
#include <WPlaylist>
#include <WTabTrack>
#include <WViewDrag>
#include <WViewResizer>
#include <WWindow>
#ifdef SK_VLC
#include <WBackendVlc>
#else
#include <WBackendFfmpeg>
#endif

//-------------------------------------------------------------------------------------------------
// Static functions
//-------------------------------------------------------------------------------------------------

// NOTE: Sky leaves this to the applications. These are the types that its QML requires.
static void registerTypes()
{
    qmlRegisterUncreatableType<WControllerApplication>("Sky", 1,0, "Sk", "Sk is not creatable");

    qmlRegisterType<WWindow>     ("Sky", 1,0, "BaseWindow");
    qmlRegisterType<WViewResizer>("Sky", 1,0, "ViewResizer");
    qmlRegisterType<WViewDrag>   ("Sky", 1,0, "ViewDrag");

    qmlRegisterType<WImageFilterColor>("Sky", 1,0, "ImageFilterColor");
    qmlRegisterType<WImageFilterMask> ("Sky", 1,0, "ImageFilterMask");

    qmlRegisterType<WDeclarativeGradient>    ("Sky", 1,0, "ScaleGradient");
    qmlRegisterType<WDeclarativeGradientStop>("Sky", 1,0, "ScaleGradientStop");

    qmlRegisterType<WDeclarativeMouseArea>       ("Sky", 1,0, "SkyMouseArea");
    qmlRegisterType<WDeclarativeMouseWatcher>    ("Sky", 1,0, "MouseWatcher");
    qmlRegisterType<WDeclarativeListVertical>    ("Sky", 1,0, "ListVertical");
    qmlRegisterType<WDeclarativeContextualPage>  ("Sky", 1,0, "ContextualPage");
    qmlRegisterType<WDeclarativeAnimated>        ("Sky", 1,0, "Animated");
    qmlRegisterType<WDeclarativeBorders>         ("Sky", 1,0, "Borders");
    qmlRegisterType<WDeclarativeImage>           ("Sky", 1,0, "SkyImage");
    qmlRegisterType<WDeclarativeImageScale>      ("Sky", 1,0, "ImageScale");
    qmlRegisterType<WDeclarativeImageSvg>        ("Sky", 1,0, "ImageSvg");
    qmlRegisterType<WDeclarativeBorderImage>     ("Sky", 1,0, "SkyBorderImage");
    qmlRegisterType<WDeclarativeBorderImageScale>("Sky", 1,0, "BorderImageScale");
    qmlRegisterType<WDeclarativeTextSvg>         ("Sky", 1,0, "TextSvg");
    qmlRegisterType<WDeclarativePlayer>          ("Sky", 1,0, "Player");
    qmlRegisterType<WDeclarativeBarcode>         ("Sky", 1,0, "Barcode");
    qmlRegisterType<WDeclarativeScanner>         ("Sky", 1,0, "Scanner");
    qmlRegisterType<WDeclarativeScannerHover>    ("Sky", 1,0, "ScannerHover");

    qmlRegisterType<WModelRange>           ("Sky", 1,0, "ModelRange");
    qmlRegisterType<WModelCompletionGoogle>("Sky", 1,0, "ModelCompletionGoogle");
    qmlRegisterType<WModelContextual>      ("Sky", 1,0, "ModelContextual");
    qmlRegisterType<WModelTabs>            ("Sky", 1,0, "ModelTabs");

    qmlRegisterUncreatableType<WAbstractBackend>("Sky", 1,0, "AbstractBackend",
                                                 "AbstractBackend is abstract");

    qmlRegisterUncreatableType<WLocalObject>("Sky", 1,0, "LocalObject", "LocalObject is abstract");
    qmlRegisterUncreatableType<WLibraryItem>("Sky", 1,0, "LibraryItem", "LibraryItem is abstract");

    qmlRegisterType<WPlaylist>("Sky", 1,0, "Playlist");

    qmlRegisterType<WTabTrack>("Sky", 1,0, "TabTrack");

#ifdef SK_VLC
    qmlRegisterType<WBackendVlc>     ("Sky", 1,0, "BackendVlc");
#else
    qmlRegisterType<WBackendFfmpeg>  ("Sky", 1,0, "BackendFfmpeg");
#endif
    qmlRegisterType<WBackendSubtitle>("Sky", 1,0, "BackendSubtitle");

    QQmlEngine * engine = wControllerDeclarative->engine();

    // NOTE: For the coverage, each function of the QML adds its name to this object.
    engine->globalObject().setProperty("covered", engine->newObject());

    wControllerDeclarative->setContextProperty("sk",                 sk);
    wControllerDeclarative->setContextProperty("controllerNetwork",  wControllerNetwork);
    wControllerDeclarative->setContextProperty("controllerPlaylist", wControllerPlaylist);
}

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

TestQml::TestQml(const QString & set)
{
    _path = QCoreApplication::applicationDirPath() + "/qml/" + set + '/';

    _view = NULL;
    _item = NULL;
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void TestQml::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);

        registerTypes();
    }

    QQmlComponent component(wControllerDeclarative->engine(),
                            QUrl::fromLocalFile(_path + "Main.qml"));

    _view = qobject_cast<WView *> (component.create());

    QVERIFY2(_view, component.errorString().C_STR);
}

void TestQml::cleanupTestCase()
{
    delete _view;

    QQmlEngine * engine = wControllerDeclarative->engine();

    QString names = engine->evaluate("Object.keys(covered).join('\\n')").toString();

    WControllerFile::writeFile(_path + "../covered.txt", names.toUtf8() + '\n');
}

void TestQml::cleanup()
{
    delete _item;

    _item = NULL;
}

//-------------------------------------------------------------------------------------------------
// Protected functions
//-------------------------------------------------------------------------------------------------

QObject * TestQml::createObject(const QString & content)
{
    QQmlComponent component(wControllerDeclarative->engine());

    // NOTE: The path gives access to the components of the set.
    component.setData("import QtQuick\nimport Sky 1.0\n" + content.toUtf8(),
                      QUrl::fromLocalFile(_path + "Test.qml"));

    QObject * object = component.create(qmlContext(_view));

    _error = component.errorString();

    return object;
}

void TestQml::load(const QString & content)
{
    // NOTE: The offscreen platform has its own warnings, we only want the ones from QML.
    QTest::failOnWarning(QRegularExpression("\\.qml:|TestQml::"));

    _item = qobject_cast<QQuickItem *> (createObject(content));

    QVERIFY2(_item, _error.C_STR);

    _item->setParentItem(_view->contentItem());
}

QVariant TestQml::run(const QString & script)
{
    QQmlExpression expression(qmlContext(_item), _item, script);

    QVariant result = expression.evaluate();

    if (expression.hasError())
    {
        qWarning("TestQml::run: %s", expression.error().toString().C_STR);
    }

    return result;
}

void TestQml::keyClicks(const QString & text)
{
    foreach (const QChar & character, text)
    {
        QTest::keyClick(_view, character.toLatin1());
    }
}
