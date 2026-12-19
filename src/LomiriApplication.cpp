/*
 * Copyright (C) 2015 Canonical Ltd.
 * Copyright (C) 2026 UBports Foundation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "LomiriApplication.h"

// Qt
#include <QLibrary>
#include <QProcess>
#include <QScreen>
#include <QQmlContext>
#include <QQmlComponent>

#include <QGSettings>

#include <libintl.h>
#include <deviceinfo.h>

// qtmir
#include <qtmir/displayconfigurationstorage.h>

// local
#include <paths.h>
#include "CachingNetworkManagerFactory.h"
#include "LomiriCommandLineParser.h"
#include "DebuggingController.h"
#include "WindowManagementPolicy.h"
#include "DisplayConfigurationStorage.h"

#include <QDebug>


LomiriApplication::LomiriApplication(int & argc, char ** argv)
    : qtmir::MirServerApplication(argc, argv, { qtmir::SetWindowManagementPolicy<WindowManagementPolicy>(),
                                                qtmir::SetDisplayConfigurationStorage<DisplayConfigurationStorage>() })
    , m_qmlArgs(this)
{
    setApplicationName(QStringLiteral("lomiri"));
    setOrganizationName(QStringLiteral("UBports"));

    setupQmlEngine();

    // The testability driver is only loaded by QApplication but not by QGuiApplication.
    // However, QApplication depends on QWidget which would add some unneeded overhead => Let's load the testability driver on our own.
    if (m_qmlArgs.hasTestability() || getenv("QT_LOAD_TESTABILITY")) {
        QLibrary testLib(QStringLiteral("qttestability"));
        if (testLib.load()) {
            typedef void (*TasInitialize)(void);
            TasInitialize initFunction = (TasInitialize)testLib.resolve("qt_testability_init");
            if (initFunction) {
                initFunction();
            } else {
                qCritical("Library qttestability resolve failed!");
            }
        } else {
            qCritical("Library qttestability load failed!");
        }
    }

    bindtextdomain("lomiri", translationDirectory().toUtf8().data());
    textdomain("lomiri");

    QScopedPointer<QGSettings> gSettings(new QGSettings("com.lomiri.Shell"));
    gSettings->reset(QStringLiteral("alwaysShowOsk"));


    QByteArray pxpguEnv = qgetenv("GRID_UNIT_PX");
    bool ok;
    int pxpgu = pxpguEnv.toInt(&ok);
    if (!ok) {
        pxpgu = 8;
    }
    m_qmlEngine->rootContext()->setContextProperty("internalGu", pxpgu);
    m_qmlEngine->rootContext()->setContextProperty(QStringLiteral("applicationArguments"), &m_qmlArgs);
    m_qmlEngine->rootContext()->setContextProperty("DebuggingController", new DebuggingController(this));

    auto component(new QQmlComponent(m_qmlEngine, m_qmlArgs.qmlfie()));
    component->create();
    if (component->status() == QQmlComponent::Error) {
        qDebug().nospace().noquote() \
            << "Lomiri encountered an unrecoverable error while loading:\n"
            << component->errorString();
        m_qmlEngine->rootContext()->setContextProperty(QStringLiteral("errorString"), component->errorString());
        auto errorComponent(new QQmlComponent(m_qmlEngine,
                                         QUrl::fromLocalFile(::qmlDirectory() + "/ErrorApplication.qml")));
        errorComponent->create();
        if (!errorComponent->errorString().isEmpty())
            qDebug().nospace().noquote() \
                << "Lomiri encountered an error while loading the error screen:\n"
                << errorComponent->errorString();
        return;
    }
}

LomiriApplication::~LomiriApplication()
{
    destroyResources();
}

void LomiriApplication::destroyResources()
{
    delete m_qmlEngine;
    m_qmlEngine = nullptr;
}

void LomiriApplication::setupQmlEngine()
{
    m_qmlEngine = new QQmlEngine(this);

    m_qmlEngine->setBaseUrl(QUrl::fromLocalFile(::qmlDirectory()));

    prependImportPaths(m_qmlEngine, ::overrideImportPaths());
    appendImportPaths(m_qmlEngine, ::fallbackImportPaths());

    DeviceInfo info;
    auto panelPath = info.contains("DisplayCutoutsCollapsed") ? "Panel/WithCutouts" : "Panel/WithoutCutouts";
    prependImportPaths(m_qmlEngine, {QDir(::qmlDirectory() + panelPath).canonicalPath()});

    m_qmlEngine->setNetworkAccessManagerFactory(new CachingNetworkManagerFactory);

    // Leave through the event loop, so that main() gets to destroy everything in order. Calling
    // ::exit() from here would destroy Qt's globals while other threads, such as the render thread
    // and the one that stores window states, are still using them.
    // Queued, as exit() does nothing if the event loop isn't running yet.
    QObject::connect(m_qmlEngine, &QQmlEngine::quit, this, [](){
        qDebug().nospace().noquote() << "Quitting Lomiri... Bye!";
        QCoreApplication::exit(0);
    }, Qt::QueuedConnection);
    QObject::connect(m_qmlEngine, &QQmlEngine::exit, this, [](int ret){
        qDebug().nospace().noquote() << "Exiting Lomiri... Bye!";
        QCoreApplication::exit(ret);
    }, Qt::QueuedConnection);
}
