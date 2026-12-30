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

// Qt includes
#include <QScopedPointer>

// Sk includes
#include <WBackendYuv>

// Test includes
#include <Test.h>

#if defined(QT_6) && defined(SK_NO_BACKENDYUV) == false

//-------------------------------------------------------------------------------------------------
// TestBackendYuv
//-------------------------------------------------------------------------------------------------

class TestBackendYuv : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void material();

    void setTextures();

    void setAdjust_data();
    void setAdjust     ();

    void setAdjustSame   ();
    void setAdjustDisable();

private: // Variables
    WBackendYuvNode * _node;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendYuv::init()
{
    _node = new WBackendYuvNode;
}

void TestBackendYuv::cleanup()
{
    delete _node;
}

//-------------------------------------------------------------------------------------------------

void TestBackendYuv::material()
{
    WBackendYuvMaterial material;

    // NOTE: The nodes share their shader.
    QCOMPARE(material.type(), _node->material.type());

    QCOMPARE(_node->QSGGeometryNode::material(), &(_node->material));

    QVERIFY((material.flags() & QSGMaterial::Blending) == 0);

    QScopedPointer<QSGMaterialShader> shader(material.createShader(
                                                 QSGRendererInterface::RenderMode2D));

    QVERIFY(shader);
}

void TestBackendYuv::setTextures()
{
    WBackendYuvMaterial & material = _node->material;

    QCOMPARE(material.update, false);

    WBackendTexture textures[3];

    _node->setTextures(textures);

    QCOMPARE(material.textures, static_cast<WBackendTexture *> (textures));

    QCOMPARE(material.update, true);

    // NOTE: The material keeps the last frame.
    _node->setTextures(NULL);

    QCOMPARE(material.textures, static_cast<WBackendTexture *> (textures));

    QCOMPARE(material.update, false);
}

//-------------------------------------------------------------------------------------------------

void TestBackendYuv::setAdjust_data()
{
    QTest::addColumn<float>    ("contrast");
    QTest::addColumn<float>    ("brightness");
    QTest::addColumn<float>    ("hue");
    QTest::addColumn<float>    ("saturation");
    QTest::addColumn<QVector3D>("color");
    QTest::addColumn<QVector3D>("result");

    // NOTE: The luma goes from 0 to 1 and the chroma is around 0.5.
    QVector3D color(0.8f, 0.7f, 0.5f);

    QTest::newRow("default") << 1.0f << 1.0f << 0.0f << 1.0f << color << color;

    QTest::newRow("contrast")   << 2.0f << 1.0f << 0.0f   << 1.0f << color
                                << QVector3D(1.1f, 0.7f, 0.5f);
    QTest::newRow("brightness") << 1.0f << 1.1f << 0.0f   << 1.0f << color
                                << QVector3D(0.9f, 0.7f, 0.5f);
    QTest::newRow("saturation") << 1.0f << 1.0f << 0.0f   << 0.0f << color
                                << QVector3D(0.8f, 0.5f, 0.5f);
    QTest::newRow("hue")        << 1.0f << 1.0f << 90.0f  << 1.0f << color
                                << QVector3D(0.8f, 0.5f, 0.3f);
    QTest::newRow("hue half")   << 1.0f << 1.0f << 180.0f << 1.0f << color
                                << QVector3D(0.8f, 0.3f, 0.5f);
}

void TestBackendYuv::setAdjust()
{
    QFETCH(float, contrast);
    QFETCH(float, brightness);
    QFETCH(float, hue);
    QFETCH(float, saturation);

    QFETCH(QVector3D, color);
    QFETCH(QVector3D, result);

    WBackendAdjust adjust;

    adjust.enable = true;

    adjust.contrast   = contrast;
    adjust.brightness = brightness;
    adjust.hue        = hue;
    adjust.saturation = saturation;
    adjust.gamma      = 2.0f;

    _node->setAdjust(adjust);

    WBackendYuvMaterial & material = _node->material;

    QCOMPARE(material.updateAdjust, true);

    QCOMPARE(material.gamma, 0.5f);

    QVector3D output = material.matrixAdjust.map(color);

    QVERIFY(qAbs(output.x() - result.x()) < 0.001f);
    QVERIFY(qAbs(output.y() - result.y()) < 0.001f);
    QVERIFY(qAbs(output.z() - result.z()) < 0.001f);
}

void TestBackendYuv::setAdjustSame()
{
    _node->setAdjust(WBackendAdjust());

    QCOMPARE(_node->material.updateAdjust, false);
}

void TestBackendYuv::setAdjustDisable()
{
    WBackendAdjust adjust;

    adjust.enable = true;

    adjust.contrast = 2.0f;
    adjust.gamma    = 2.0f;

    _node->setAdjust(adjust);

    adjust.enable = false;

    _node->setAdjust(adjust);

    QVERIFY(_node->material.matrixAdjust.isIdentity());

    QCOMPARE(_node->material.gamma, 1.0f);
}

W_TEST(TestBackendYuv)
#include "TestBackendYuv.moc"

#endif // SK_NO_BACKENDYUV
