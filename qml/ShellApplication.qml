/*
* Copyright (C) 2016 Canonical Ltd.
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

import QtQuick 2.15
import QtQml 2.15
import QtQuick.Window 2.2
import WindowManager 1.0
import QtMir.Application 0.1

Instantiator {
    id: root
    model: Screens

    onObjectAdded: (index, newScreen) => {
        console.log(newScreen.objectName + " added.");
        if (index === 0)
            return;

        // Move windows to the external monitor on phone and tablet as
        // otherwise they would stay on an unreachable internal screen.
        let firstScreen = root.objectAt(0);
        if (firstScreen == null)
            return;

        if (firstScreen.screen.formFactor == Mir.FormFactorPhone ||
              firstScreen.screen.formFactor == Mir.FormFactorTablet) {
            let target = newScreen.screen.currentWorkspace;
            for (let i = firstScreen.screen.workspaces.count - 1; i >= 0; i--) {
                let source = firstScreen.screen.workspaces.get(i);
                WorkspaceManager.moveWorkspaceContentToWorkspace(target, source);
            }
        }
    }

    onObjectRemoved: (index, removedScreen) => {
        console.log(removedScreen.objectName + " removed.")

        if (index === 0 || root.count === 0)
            return;

        let firstScreen = root.objectAt(0);
        let target = firstScreen.screen.workspaces.get(0);

        for (let i = removedScreen.screen.workspaces.count - 1; i >= 0; i--) {
            let source = removedScreen.screen.workspaces.get(i);
            WorkspaceManager.moveWorkspaceContentToWorkspace(target, source);
        }

        // Cause a removal of the external monitor to re-activate the internal screen
        firstScreen.screen.active = true;
    }

    ShellScreen {
        id: window
        objectName: "screen"+index
        screen: model.screen
        screenIndex: index
        visible: screen != null
        visibility: applicationArguments.hasFullscreen ? Window.FullScreen : Window.Windowed
        flags: applicationArguments.hasFrameless ? Qt.FramelessWindowHint : 0

        Binding {
            when: applicationArguments.hasGeometry
            target: window
            restoreMode: Binding.RestoreBinding
            property: "width"
            value: applicationArguments.windowGeometry.width
        }
        Binding {
            when: applicationArguments.hasGeometry
            target: window
            restoreMode: Binding.RestoreBinding
            property: "height"
            value: applicationArguments.windowGeometry.height
        }

        Component.onCompleted: if (primary) screen.active = true
        onPrimaryChanged: if (primary) screen.active = true
    }

    property var windowManagerSurfaceManagerBinding: Binding {
        target: WindowManagerObjects
        restoreMode: Binding.RestoreBinding
        property: "surfaceManager"
        value: SurfaceManager
    }
    property var windowManagerApplicationManagerBinding: Binding {
        target: WindowManagerObjects
        restoreMode: Binding.RestoreBinding
        property: "applicationManager"
        value: ApplicationManager
    }

    Component.onDestruction: {
        WindowManagerObjects.surfaceManager = null;
        WindowManagerObjects.applicationManager = null;
    }
}
