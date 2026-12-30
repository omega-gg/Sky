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

#ifndef TESTWAVE_H
#define TESTWAVE_H

// Qt includes
#include <QDataStream>

//-------------------------------------------------------------------------------------------------
// Static functions

// NOTE: A WAV file with a silence, in 16 bits mono at 8000 Hz.
static inline QByteArray createWave(int msec)
{
    QByteArray data;

    QDataStream stream(&data, QIODevice::WriteOnly);

    stream.setByteOrder(QDataStream::LittleEndian);

    quint32 size = msec * 16;

    stream.writeRawData("RIFF", 4);

    stream << size + 36;

    stream.writeRawData("WAVEfmt ", 8);

    // NOTE: The format, the channels, the rate, the bytes per second, the alignment and the bits.
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(8000) << quint32(16000)
           << quint16(2) << quint16(16);

    stream.writeRawData("data", 4);

    stream << size;

    return data + QByteArray(size, 0);
}

#endif // TESTWAVE_H
