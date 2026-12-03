//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkMedia.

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

#include "WChromecastScanner.h"

#ifndef SK_NO_CHROMECASTSCANNER

// Qt includes
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
#include <QSocketNotifier>
#include <QtEndian>
#else
#include <QUdpSocket>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#endif

//-------------------------------------------------------------------------------------------------
// Static variables

static const char * CHROMECASTSCANNER_SERVICE = "_googlecast._tcp";

#if (defined(Q_OS_MACOS) || defined(Q_OS_IOS)) == false

static const char * CHROMECASTSCANNER_DOMAIN = "_googlecast._tcp.local";

static const char * CHROMECASTSCANNER_ADDRESS = "224.0.0.251";

static const int CHROMECASTSCANNER_PORT = 5353;

static const int CHROMECASTSCANNER_A   =  1;
static const int CHROMECASTSCANNER_PTR = 12;
static const int CHROMECASTSCANNER_TXT = 16;
static const int CHROMECASTSCANNER_SRV = 33;

// NOTE: We ask every 3 seconds, a device goes after 3 rounds without an answer.
static const int CHROMECASTSCANNER_INTERVAL = 3000;
static const int CHROMECASTSCANNER_ROUNDS   = 3;

#endif

//-------------------------------------------------------------------------------------------------
// Static functions

// NOTE: The 'ca' entry is a set of capabilities, the first one is the video output.
static bool getVideo(const QByteArray & capabilities)
{
    if (capabilities.isEmpty()) return true;

    return (capabilities.toInt() & 1);
}

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)

static QByteArray getValue(uint16_t length, const unsigned char * text, const char * key)
{
    uint8_t size;

    const void * value = TXTRecordGetValuePtr(length, text, key, &size);

    if (value == NULL) return QByteArray();

    return QByteArray(static_cast<const char *> (value), size);
}

//-------------------------------------------------------------------------------------------------

static void DNSSD_API onAddress(DNSServiceRef, DNSServiceFlags, uint32_t,
                                DNSServiceErrorType error, const char *,
                                const struct sockaddr * address, uint32_t, void * context)
{
    WChromecastService * service = static_cast<WChromecastService *> (context);

    WChromecastScannerPrivate * d = service->scanner;

    d->unwatch(service);

    if (error != kDNSServiceErr_NoError) return;

    service->device.address = QHostAddress(address);

    d->addService(service);
}

static void DNSSD_API onResolve(DNSServiceRef, DNSServiceFlags, uint32_t index,
                                DNSServiceErrorType error, const char *, const char * host,
                                uint16_t port, uint16_t length, const unsigned char * text,
                                void * context)
{
    WChromecastService * service = static_cast<WChromecastService *> (context);

    WChromecastScannerPrivate * d = service->scanner;

    d->unwatch(service);

    if (error != kDNSServiceErr_NoError) return;

    WChromecastDevice & device = service->device;

    device.name  = QString::fromUtf8(getValue(length, text, "fn"));
    device.model = QString::fromUtf8(getValue(length, text, "md"));

    device.port = qFromBigEndian(port);

    device.video = getVideo(getValue(length, text, "ca"));

    DNSServiceRef ref;

    if (DNSServiceGetAddrInfo(&ref, 0, index, kDNSServiceProtocol_IPv4, host, onAddress,
                              service) != kDNSServiceErr_NoError) return;

    service->ref = ref;

    service->notifier = d->watch(ref);
}

static void DNSSD_API onBrowse(DNSServiceRef, DNSServiceFlags flags, uint32_t index,
                               DNSServiceErrorType error, const char * name, const char * type,
                               const char * domain, void * context)
{
    if (error != kDNSServiceErr_NoError) return;

    WChromecastScannerPrivate * d = static_cast<WChromecastScannerPrivate *> (context);

    QString id = QString::fromUtf8(name);

    if ((flags & kDNSServiceFlagsAdd) == 0)
    {
        d->removeService(id);

        return;
    }

    if (d->services.contains(id)) return;

    WChromecastService * service = d->getService(id);

    DNSServiceRef ref;

    if (DNSServiceResolve(&ref, 0, index, name, type, domain, onResolve,
                          service) != kDNSServiceErr_NoError) return;

    service->ref = ref;

    service->notifier = d->watch(ref);
}

#else

static int readShort(const QByteArray & data, int index)
{
    return (uchar(data.at(index)) << 8) | uchar(data.at(index + 1));
}

// NOTE: A name is a list of labels, a label may point to the rest of the name elsewhere. A broken
//       name ends the message.
static QString readName(const QByteArray & data, int * index)
{
    QString name;

    int at = *index;

    bool jumped = false;

    for (int i = 0; i < 128 && at < data.size(); i++)
    {
        int length = uchar(data.at(at));

        if (length == 0)
        {
            if (jumped == false) *index = at + 1;

            return name;
        }

        if ((length & 0xc0) == 0xc0)
        {
            if (at + 1 >= data.size()) break;

            if (jumped == false) *index = at + 2;

            jumped = true;

            at = ((length & 0x3f) << 8) | uchar(data.at(at + 1));

            continue;
        }

        if (name.isEmpty() == false) name.append('.');

        name.append(QString::fromUtf8(data.mid(at + 1, length)));

        at += length + 1;
    }

    *index = data.size();

    return QString();
}

// NOTE: The id of a service is its name before the domain.
static QString getId(const QString & name)
{
    int index = name.indexOf(QString('.') + CHROMECASTSCANNER_SERVICE, 0, Qt::CaseInsensitive);

    if (index == -1) return QString();

    return name.left(index);
}

#endif

//=================================================================================================
// WChromecastScannerPrivate
//=================================================================================================

WChromecastScannerPrivate::WChromecastScannerPrivate(WChromecastScanner * p) : WPrivate(p) {}

/* virtual */ WChromecastScannerPrivate::~WChromecastScannerPrivate()
{
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    foreach (WChromecastService * service, services)
    {
        unwatch(service);
    }

    if (browse) DNSServiceRefDeallocate(browse);
#endif

    qDeleteAll(services);
}

//-------------------------------------------------------------------------------------------------

void WChromecastScannerPrivate::init()
{
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    if (DNSServiceBrowse(&browse, 0, 0, CHROMECASTSCANNER_SERVICE, NULL, onBrowse,
                         this) == kDNSServiceErr_NoError)
    {
        watch(browse);
    }
    else browse = NULL;
#else
    Q_Q(WChromecastScanner);

    round = 0;

    // NOTE: We ask from a port of our own, the devices answer it directly (legacy unicast): no
    //       multicast to receive, so no conflict on port 5353 and no lock on Android.
    socket = new QUdpSocket(q);

    socket->bind(QHostAddress::AnyIPv4, 0);

    QObject::connect(socket, &QUdpSocket::readyRead, q, [this] { onRead(); });

    QObject::connect(&timer, &QTimer::timeout, q, [this] { onTimer(); });

    timer.start(CHROMECASTSCANNER_INTERVAL);

    onTimer();
#endif
}

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WChromecastService * WChromecastScannerPrivate::getService(const QString & id)
{
    WChromecastService * service = services.value(id);

    if (service) return service;

    service = new WChromecastService;

    service->device.id = id;

    service->device.port = 0;

    service->device.video = true;

    service->added = false;

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    service->scanner = this;

    service->ref = NULL;

    service->notifier = NULL;
#else
    service->round = round;
#endif

    services.insert(id, service);

    return service;
}

void WChromecastScannerPrivate::addService(WChromecastService * service)
{
    if (service->added) return;

    service->added = true;

    Q_Q(WChromecastScanner);

    emit q->deviceAdded(service->device);
}

void WChromecastScannerPrivate::removeService(const QString & id)
{
    WChromecastService * service = services.take(id);

    if (service == NULL) return;

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    unwatch(service);
#endif

    if (service->added)
    {
        Q_Q(WChromecastScanner);

        emit q->deviceRemoved(id);
    }

    delete service;
}

//-------------------------------------------------------------------------------------------------

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)

// NOTE: Bonjour calls back from DNSServiceProcessResult, when the socket of a request has data.
QSocketNotifier * WChromecastScannerPrivate::watch(DNSServiceRef ref)
{
    Q_Q(WChromecastScanner);

    QSocketNotifier * notifier = new QSocketNotifier(DNSServiceRefSockFD(ref),
                                                     QSocketNotifier::Read, q);

    QObject::connect(notifier, &QSocketNotifier::activated, q, [ref]
    {
        DNSServiceProcessResult(ref);
    });

    return notifier;
}

// NOTE: This may be called from the callback of the request, its notifier goes later.
void WChromecastScannerPrivate::unwatch(WChromecastService * service)
{
    if (service->ref == NULL) return;

    service->notifier->setEnabled(false);

    service->notifier->deleteLater();

    service->notifier = NULL;

    DNSServiceRefDeallocate(service->ref);

    service->ref = NULL;
}

#else

void WChromecastScannerPrivate::sendQuery(const QString & name, int type)
{
    QByteArray data(12, 0);

    // NOTE: One question.
    data[5] = 1;

    foreach (const QString & label, name.split('.'))
    {
        QByteArray bytes = label.toUtf8();

        data.append(char(bytes.size()));

        data.append(bytes);
    }

    data.append(char(0));

    data.append(char(0));
    data.append(char(type));

    // NOTE: The class IN.
    data.append(char(0));
    data.append(char(1));

    QHostAddress address(CHROMECASTSCANNER_ADDRESS);

    // NOTE: We ask on each network, the default one may be a virtual adapter.
    foreach (const QNetworkInterface & interface, QNetworkInterface::allInterfaces())
    {
        QNetworkInterface::InterfaceFlags flags = interface.flags();

        if ((flags & QNetworkInterface::IsRunning) == 0
            ||
            (flags & QNetworkInterface::CanMulticast) == 0
            ||
            (flags & QNetworkInterface::IsLoopBack)) continue;

        socket->setMulticastInterface(interface);

        socket->writeDatagram(data, address, CHROMECASTSCANNER_PORT);
    }
}

void WChromecastScannerPrivate::applyRecord(const QByteArray & data, const QString & name,
                                            int type, quint32 ttl, int index, int length)
{
    if (type == CHROMECASTSCANNER_A)
    {
        if (length != 4) return;

        quint32 ip = (quint32(readShort(data, index)) << 16) | readShort(data, index + 2);

        addresses.insert(name.toLower(), QHostAddress(ip));

        return;
    }

    if (type == CHROMECASTSCANNER_PTR)
    {
        if (name.compare(CHROMECASTSCANNER_DOMAIN, Qt::CaseInsensitive)) return;

        QString id = getId(readName(data, &index));

        if (id.isEmpty()) return;

        // NOTE: A record without time to live says the device leaves.
        if (ttl == 0)
        {
            removeService(id);

            return;
        }

        getService(id)->round = round;

        return;
    }

    QString id = getId(name);

    if (id.isEmpty()) return;

    WChromecastService * service = getService(id);

    WChromecastDevice & device = service->device;

    if (type == CHROMECASTSCANNER_SRV)
    {
        if (length < 7) return;

        device.port = readShort(data, index + 4);

        index += 6;

        service->host = readName(data, &index);
    }
    else if (type == CHROMECASTSCANNER_TXT)
    {
        int end = index + length;

        while (index < end)
        {
            int size = uchar(data.at(index));

            QByteArray entry = data.mid(index + 1, size);

            index += size + 1;

            int separator = entry.indexOf('=');

            if (separator == -1) continue;

            QByteArray key   = entry.left(separator);
            QByteArray value = entry.mid (separator + 1);

            if      (key == "fn") device.name  = QString::fromUtf8(value);
            else if (key == "md") device.model = QString::fromUtf8(value);
            else if (key == "ca") device.video = getVideo(value);
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WChromecastScannerPrivate::onRead()
{
    while (socket->hasPendingDatagrams())
    {
        QByteArray data = socket->receiveDatagram().data();

        if (data.size() < 12) continue;

        int index = 12;

        for (int i = readShort(data, 4); i > 0; i--)
        {
            readName(data, &index);

            index += 4;
        }

        // NOTE: The answers, then the authority and additional records.
        int count = readShort(data, 6) + readShort(data, 8) + readShort(data, 10);

        while (count > 0 && index < data.size())
        {
            count--;

            QString name = readName(data, &index);

            if (index + 10 > data.size()) break;

            int type = readShort(data, index);

            quint32 ttl = (quint32(readShort(data, index + 4)) << 16) | readShort(data, index + 6);

            int length = readShort(data, index + 8);

            index += 10;

            if (index + length > data.size()) break;

            applyRecord(data, name, type, ttl, index, length);

            index += length;
        }
    }

    foreach (WChromecastService * service, services)
    {
        if (service->added || service->device.name.isEmpty()) continue;

        QHostAddress address = addresses.value(service->host.toLower());

        if (address.isNull()) continue;

        service->device.address = address;

        addService(service);
    }
}

void WChromecastScannerPrivate::onTimer()
{
    round++;

    foreach (WChromecastService * service, services.values())
    {
        if (round - service->round > CHROMECASTSCANNER_ROUNDS)
        {
            removeService(service->device.id);
        }
    }

    sendQuery(CHROMECASTSCANNER_DOMAIN, CHROMECASTSCANNER_PTR);

    // NOTE: A device that did not tell everything in its answer gets asked the rest.
    foreach (WChromecastService * service, services)
    {
        if (service->added) continue;

        WChromecastDevice & device = service->device;

        if (device.port == 0 || device.name.isEmpty())
        {
            QString name = device.id + '.' + CHROMECASTSCANNER_DOMAIN;

            sendQuery(name, CHROMECASTSCANNER_SRV);
            sendQuery(name, CHROMECASTSCANNER_TXT);
        }
        else sendQuery(service->host, CHROMECASTSCANNER_A);
    }
}

#endif

//=================================================================================================
// WChromecastScanner
//=================================================================================================

/* explicit */ WChromecastScanner::WChromecastScanner(QObject * parent)
    : QObject(parent), WPrivatable(new WChromecastScannerPrivate(this))
{
    Q_D(WChromecastScanner); d->init();
}

#endif // SK_NO_CHROMECASTSCANNER
