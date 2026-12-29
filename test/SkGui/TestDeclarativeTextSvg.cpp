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

// Sk includes
#include <WDeclarativeTextSvg>
#include <WImageFilterColor>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeTextSvg
//-------------------------------------------------------------------------------------------------

class TestDeclarativeTextSvg : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void settings();

    void text    ();
    void size    ();
    void escaped ();
    void loadMode();

    void style_data();
    void style     ();

    void font_data();
    void font     ();

    void gradient();

    void align_data();
    void align     ();

    void zoom();

    void scaleDelayed();

private: // Functions
    void load();

    QRect rect(const QColor & color);

private: // Variables
    TestItem * _view;

    WDeclarativeTextSvg * _item;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: The item loads its text once the QML is complete.
void TestDeclarativeTextSvg::load()
{
    static_cast<QQmlParserStatus *> (_item)->componentComplete();
}

// NOTE: This returns the area of the pixels that are close to the color.
QRect TestDeclarativeTextSvg::rect(const QColor & color)
{
    QImage shot = _view->grabWindow();

    QRect rect;

    for (int y = 0; y < shot.height(); y++)
    {
        for (int x = 0; x < shot.width(); x++)
        {
            QColor pixel = shot.pixelColor(x, y);

            if (qAbs(pixel.red  () - color.red  ()) < 64 &&
                qAbs(pixel.green() - color.green()) < 64 &&
                qAbs(pixel.blue () - color.blue ()) < 64)
            {
                rect = rect.united(QRect(x, y, 1, 1));
            }
        }
    }

    return rect;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::init()
{
    _view = new TestItem(100, 60);

    _item = new WDeclarativeTextSvg;

    static_cast<QQmlParserStatus *> (_item)->classBegin();

    _view->add(_item, 100, 60);

    QFont font;

    font.setPixelSize(40);

    _item->setFont (font);
    _item->setColor(Qt::red);
}

void TestDeclarativeTextSvg::cleanup()
{
    delete _item;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::create()
{
    WDeclarativeTextSvg item;

    QCOMPARE(item.textWidth   (), 0);
    QCOMPARE(item.textHeight  (), 0);
    QCOMPARE(item.marginWidth (), 0);
    QCOMPARE(item.marginHeight(), 0);
    QCOMPARE(item.multiplier  (), 1.0);
    QCOMPARE(item.zoom        (), 1.0);
    QCOMPARE(item.styleSize   (), 1);

    QCOMPARE(item.style  (), WDeclarativeTextSvg::Normal);
    QCOMPARE(item.outline(), WDeclarativeTextSvg::OutlineNormal);
    QCOMPARE(item.hAlign (), WDeclarativeTextSvg::AlignLeft);
    QCOMPARE(item.vAlign (), WDeclarativeTextSvg::AlignTop);

    QVERIFY(item.text().isEmpty());

    QVERIFY(item.gradient() == NULL);

    QVERIFY(item.scaleDelayed());
    QVERIFY(item.scaleLater  ());
}

void TestDeclarativeTextSvg::settings()
{
    WDeclarativeTextSvg item;

    WDeclarativeGradient gradient;

    QList<QSignalSpy *> spies;

    spies.append(new QSignalSpy(&item, SIGNAL(marginWidthChanged        ())));
    spies.append(new QSignalSpy(&item, SIGNAL(marginHeightChanged       ())));
    spies.append(new QSignalSpy(&item, SIGNAL(multiplierChanged         ())));
    spies.append(new QSignalSpy(&item, SIGNAL(zoomChanged               ())));
    spies.append(new QSignalSpy(&item, SIGNAL(horizontalAlignmentChanged())));
    spies.append(new QSignalSpy(&item, SIGNAL(verticalAlignmentChanged  ())));
    spies.append(new QSignalSpy(&item, SIGNAL(textChanged               ())));
    spies.append(new QSignalSpy(&item, SIGNAL(loadModeChanged           ())));
    spies.append(new QSignalSpy(&item, SIGNAL(fontChanged               ())));
    spies.append(new QSignalSpy(&item, SIGNAL(colorChanged              ())));
    spies.append(new QSignalSpy(&item, SIGNAL(gradientChanged           ())));
    spies.append(new QSignalSpy(&item, SIGNAL(styleChanged              ())));
    spies.append(new QSignalSpy(&item, SIGNAL(outlineChanged            ())));
    spies.append(new QSignalSpy(&item, SIGNAL(styleColorChanged         ())));
    spies.append(new QSignalSpy(&item, SIGNAL(styleSizeChanged          ())));
    spies.append(new QSignalSpy(&item, SIGNAL(scaleDelayedChanged       ())));
    spies.append(new QSignalSpy(&item, SIGNAL(scaleDelayChanged         ())));
    spies.append(new QSignalSpy(&item, SIGNAL(scaleLaterChanged         ())));

    QFont font;

    font.setPixelSize(21);

    for (int i = 0; i < 2; i++)
    {
        item.setMarginWidth (1);
        item.setMarginHeight(2);
        item.setMultiplier  (3.0);
        item.setZoom        (4.0);
        item.setHAlign      (WDeclarativeTextSvg::AlignRight);
        item.setVAlign      (WDeclarativeTextSvg::AlignBottom);
        item.setText        ("a");
        item.setLoadMode    (WDeclarativeTextSvg::LoadVisible);
        item.setFont        (font);
        item.setColor       (Qt::red);
        item.setGradient    (&gradient);
        item.setStyle       (WDeclarativeTextSvg::Raised);
        item.setOutline     (WDeclarativeTextSvg::OutlineRound);
        item.setStyleColor  (Qt::blue);
        item.setStyleSize   (5);
        item.setScaleDelayed(false);
        item.setScaleDelay  (6);
        item.setScaleLater  (false);
    }

    foreach (QSignalSpy * spy, spies)
    {
        QVERIFY2(spy->count() == 1, spy->signal().constData());
    }

    qDeleteAll(spies);

    QCOMPARE(item.marginWidth (), 1);
    QCOMPARE(item.marginHeight(), 2);
    QCOMPARE(item.multiplier  (), 3.0);
    QCOMPARE(item.zoom        (), 4.0);
    QCOMPARE(item.hAlign      (), WDeclarativeTextSvg::AlignRight);
    QCOMPARE(item.vAlign      (), WDeclarativeTextSvg::AlignBottom);
    QCOMPARE(item.text        (), QString("a"));
    QCOMPARE(item.loadMode    (), WDeclarativeTextSvg::LoadVisible);
    QCOMPARE(item.font        (), font);
    QCOMPARE(item.color       (), QColor(Qt::red));
    QCOMPARE(item.style       (), WDeclarativeTextSvg::Raised);
    QCOMPARE(item.outline     (), WDeclarativeTextSvg::OutlineRound);
    QCOMPARE(item.styleColor  (), QColor(Qt::blue));
    QCOMPARE(item.styleSize   (), 5);
    QCOMPARE(item.scaleDelay  (), 6);

    QVERIFY(item.gradient() == &gradient);

    QVERIFY(item.scaleDelayed() == false);
    QVERIFY(item.scaleLater  () == false);

    item.setGradient(NULL);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::text()
{
    _item->setText("H");

    QCOMPARE(_item->textWidth(), 0);

    load();

    QFontMetrics metrics(_item->font());

    QCOMPARE(_item->textWidth (), metrics.horizontalAdvance("H"));
    QCOMPARE(_item->textHeight(), metrics.height());

    QVERIFY(rect(Qt::red).isEmpty() == false);

    _item->setColor(Qt::blue);

    QVERIFY(rect(Qt::red ).isEmpty());
    QVERIFY(rect(Qt::blue).isEmpty() == false);

    _item->setText("");

    QCOMPARE(_item->textWidth (), 0);
    QCOMPARE(_item->textHeight(), 0);

    QVERIFY(rect(Qt::blue).isEmpty());
}

void TestDeclarativeTextSvg::size()
{
    _item->setText("HH");

    load();

    int width  = _item->textWidth ();
    int height = _item->textHeight();

    QCOMPARE(_item->implicitWidth (), width);
    QCOMPARE(_item->implicitHeight(), height);

    _item->setMarginWidth (3);
    _item->setMarginHeight(4);

    QCOMPARE(_item->implicitWidth (), width  + 6);
    QCOMPARE(_item->implicitHeight(), height + 8);

    _item->setZoom(2.0);

    QCOMPARE(_item->implicitWidth (), width  * 2 + 6);
    QCOMPARE(_item->implicitHeight(), height * 2 + 8);

    _item->setMultiplier(1.5);

    QCOMPARE(_item->textWidth(), (int) (width * 1.5));
}

void TestDeclarativeTextSvg::escaped()
{
    _item->setText("<");

    load();

    // NOTE: The renderer has a warning when the content is not valid.
    QVERIFY(rect(Qt::red).isEmpty() == false);
}

void TestDeclarativeTextSvg::loadMode()
{
    _item->setLoadMode(WDeclarativeTextSvg::LoadVisible);

    _item->setVisible(false);

    _item->setText("H");

    load();

    QCOMPARE(_item->textWidth(), 0);

    _item->setVisible(true);

    int width = _item->textWidth();

    QVERIFY(width > 0);

    _item->setVisible(false);

    _item->setText("HH");

    QCOMPARE(_item->textWidth(), width);

    _item->setLoadMode(WDeclarativeTextSvg::LoadAlways);

    QVERIFY(_item->textWidth() > width);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::style_data()
{
    QTest::addColumn<int>("style");
    QTest::addColumn<int>("outline");
    QTest::addColumn<int>("margin");

    int normal = WDeclarativeTextSvg::OutlineNormal;
    int round  = WDeclarativeTextSvg::OutlineRound;

    QTest::newRow("outline")       << (int) WDeclarativeTextSvg::Outline << normal << 8;
    QTest::newRow("outline round") << (int) WDeclarativeTextSvg::Outline << round  << 8;
    QTest::newRow("raised")        << (int) WDeclarativeTextSvg::Raised  << normal << 0;
    QTest::newRow("sunken")        << (int) WDeclarativeTextSvg::Sunken  << normal << 0;
    QTest::newRow("glow")          << (int) WDeclarativeTextSvg::Glow    << normal << 8;
}

void TestDeclarativeTextSvg::style()
{
    QFETCH(int, style);
    QFETCH(int, outline);
    QFETCH(int, margin);

    _item->setText("H");

    load();

    int width  = _item->textWidth ();
    int height = _item->textHeight();

    QVERIFY(rect(Qt::blue).isEmpty());

    _item->setStyle     (static_cast<WDeclarativeTextSvg::TextStyle>   (style));
    _item->setOutline   (static_cast<WDeclarativeTextSvg::TextOutline> (outline));
    _item->setStyleColor(Qt::blue);
    _item->setStyleSize (4);

    QCOMPARE(_item->textWidth (), width  + margin);
    QCOMPARE(_item->textHeight(), height + margin);

    QVERIFY(rect(Qt::blue).isEmpty() == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::font_data()
{
    QTest::addColumn<int>("weight");
    QTest::addColumn<int>("style");

    QTest::newRow("light")   << (int) QFont::Light  << (int) QFont::StyleNormal;
    QTest::newRow("bold")    << (int) QFont::Bold   << (int) QFont::StyleNormal;
    QTest::newRow("black")   << (int) QFont::Black  << (int) QFont::StyleNormal;
    QTest::newRow("italic")  << (int) QFont::Normal << (int) QFont::StyleItalic;
    QTest::newRow("oblique") << (int) QFont::Normal << (int) QFont::StyleOblique;
}

void TestDeclarativeTextSvg::font()
{
    QFETCH(int, weight);
    QFETCH(int, style);

    QFont font = _item->font();

    font.setWeight(static_cast<QFont::Weight> (weight));
    font.setStyle (static_cast<QFont::Style>  (style));

    _item->setFont(font);
    _item->setText("H");

    load();

    QCOMPARE(_item->textWidth(), QFontMetrics(font).horizontalAdvance("H"));

    QVERIFY(rect(Qt::red).isEmpty() == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::gradient()
{
    WDeclarativeGradient gradient;

    WDeclarativeGradientStop stopA(&gradient);
    WDeclarativeGradientStop stopB(&gradient);

    stopA.setPosition(0.0);
    stopB.setPosition(1.0);

    stopA.setColor(Qt::green);
    stopB.setColor(Qt::green);

    QQmlListProperty<WDeclarativeGradientStop> stops = gradient.stops();

    stops.append(&stops, &stopA);
    stops.append(&stops, &stopB);

    _item->setText("H");

    _item->setGradient(&gradient);

    load();

    QVERIFY(rect(Qt::red  ).isEmpty());
    QVERIFY(rect(Qt::green).isEmpty() == false);

    // NOTE: The text follows the gradient.
    stopA.setColor(Qt::blue);
    stopB.setColor(Qt::blue);

    QVERIFY(rect(Qt::blue).isEmpty() == false);

    gradient.setType(WDeclarativeGradient::LinearHorizontal);

    QVERIFY(rect(Qt::blue).isEmpty() == false);

    _item->setGradient(NULL);

    QVERIFY(rect(Qt::red).isEmpty() == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::align_data()
{
    QTest::addColumn<int>  ("hAlign");
    QTest::addColumn<int>  ("vAlign");
    QTest::addColumn<qreal>("factor");

    QTest::newRow("start")  << (int) WDeclarativeTextSvg::AlignLeft
                            << (int) WDeclarativeTextSvg::AlignTop << 0.0;

    QTest::newRow("center") << (int) WDeclarativeTextSvg::AlignHCenter
                            << (int) WDeclarativeTextSvg::AlignVCenter << 0.5;

    QTest::newRow("end")    << (int) WDeclarativeTextSvg::AlignRight
                            << (int) WDeclarativeTextSvg::AlignBottom << 1.0;
}

void TestDeclarativeTextSvg::align()
{
    QFETCH(int,   hAlign);
    QFETCH(int,   vAlign);
    QFETCH(qreal, factor);

    _view->resize(200, 120);

    _item->setSize(QSizeF(200, 120));

    _item->setText("H");

    load();

    QRect rectA = rect(Qt::red);

    _item->setHAlign(static_cast<WDeclarativeTextSvg::HAlignment> (hAlign));
    _item->setVAlign(static_cast<WDeclarativeTextSvg::VAlignment> (vAlign));

    QRect rectB = rect(Qt::red);

    QCOMPARE(rectB.size(), rectA.size());

    QCOMPARE(rectB.x() - rectA.x(), (int) ((200 - _item->textWidth ()) * factor));
    QCOMPARE(rectB.y() - rectA.y(), (int) ((120 - _item->textHeight()) * factor));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeTextSvg::zoom()
{
    _view->resize(200, 120);

    _item->setSize(QSizeF(200, 120));

    _item->setText("H");

    load();

    int width = rect(Qt::red).width();

    _item->setZoom(2.0);

    QVERIFY(qAbs(rect(Qt::red).width() - width * 2) <= 2);
}

void TestDeclarativeTextSvg::scaleDelayed()
{
    _item->setScaleDelay(20);

    _item->setText("H");

    load();

    QRect rectA = rect(Qt::red);

    // NOTE: The text keeps its size when the item changes.
    _item->setSize(QSizeF(80, 50));

    QCOMPARE(rect(Qt::red), rectA);

    QTest::qWait(40);

    QCOMPARE(rect(Qt::red), rectA);

    _item->setSize(QSizeF(90, 55));

    _item->setScaleDelayed(false);

    QCOMPARE(rect(Qt::red), rectA);
}

W_TEST(TestDeclarativeTextSvg)

#include "TestDeclarativeTextSvg.moc"
