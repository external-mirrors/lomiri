/*
 * Copyright (C) 2015 Canonical Ltd.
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
import QtTest 1.0
import Lomiri.SelfTest 0.1
import UInput 0.1
import AccountsService 0.1
import "../../../qml/Components"


Rectangle {
    id: root
    width: units.gu(50)
    height: units.gu(70)
    color: "black"

    VirtualTouchPad {
        id: touchScreenPad
        width: parent.width
        height: parent.height
        property int internalGu: units.gu(1)
        settings: QtObject {
            property bool touchpadTutorialHasRun: true
            property bool oskEnabled: true
        }
    }

    SignalSpy {
        id: createSpy
        target: UInput
        signalName: "touchpadCreated"
    }
    SignalSpy {
        id: removeSpy
        target: UInput
        signalName: "touchpadRemoved"
    }
    SignalSpy {
        id: updateSpy
        target: UInput
        signalName: "touchpadUpdated"
    }

    LomiriTestCase {
        id: testCase
        name: "VirtualTouchPad"
        when: windowShown

        function init() {
            AccountsService.virtualTouchpadButtons = true;
            touchScreenPad.width = root.width;
            touchScreenPad.height = root.height;
            waitForRendering(touchScreenPad);
            createSpy.clear();
            removeSpy.clear();
            updateSpy.clear();
        }

        function test_click() {
            var touchPadArea = findChild(touchScreenPad, "touchPadArea");
            tap(touchPadArea)
            tryCompare(updateSpy, "count", 2) // touch + release
        }

        function test_doubleClick() {
            var touchPadArea = findChild(touchScreenPad, "touchPadArea");
            tap(touchPadArea)
            tap(touchPadArea)
            tryCompare(updateSpy, "count", 4) // 2 * (touch + release)
        }

        function test_move() {
            var touchPadArea = findChild(touchScreenPad, "touchPadArea");

            var moveDiff = units.gu(2);
            var moveSteps = 5;

            touchFlick(touchPadArea, units.gu(1), units.gu(1), units.gu(1) + moveDiff, units.gu(1) + moveDiff, true, true, 10, moveSteps)

            tryCompare(updateSpy, "count", moveSteps + 2) // touch + 5 moves + release
        }

        function test_recreateOnResize() {
            touchScreenPad.width = units.gu(70);
            touchScreenPad.height = units.gu(50);

            const buttonRow = findChild(touchScreenPad, "buttonRow");
            tryCompare(createSpy, "count", 1);
            compare(createSpy.signalArguments[0][0], units.gu(70));
            compare(createSpy.signalArguments[0][1], buttonRow.y);
            verify(buttonRow.y < units.gu(50));
            tryCompare(removeSpy, "count", 1);
        }

        function test_toggleButtons() {
            var buttonRow = findChild(touchScreenPad, "buttonRow");

            AccountsService.virtualTouchpadButtons = false;
            tryCompare(createSpy, "count", 1);
            compare(createSpy.signalArguments[0][1], touchScreenPad.height);
            compare(buttonRow.visible, false);

            AccountsService.virtualTouchpadButtons = true;
            tryCompare(createSpy, "count", 2);
            compare(createSpy.signalArguments[1][1], buttonRow.y);
            compare(buttonRow.visible, true);
        }

        function test_tutorial() {
            var oskButton = findChild(touchScreenPad, "oskButton");
            var leftButton = findChild(touchScreenPad, "leftButton");
            var rightButton = findChild(touchScreenPad, "rightButton");
            var touchPad = findChild(touchScreenPad, "virtualTouchPad")
            var tutorial = findInvisibleChild(touchScreenPad, "tutorialAnimation")
            var tutorialFinger1 = findChild(touchScreenPad, "tutorialFinger1");
            var tutorialFinger2 = findChild(touchScreenPad, "tutorialFinger2");
            var tutorialLabel = findChild(touchScreenPad, "tutorialLabel");
            var tutorialImage = findChild(touchScreenPad, "tutorialImage");

            // run the tutorial
            touchScreenPad.runTutorial();
            tryCompare(tutorial, "running", true)

            // Wait for it to pause
            tryCompare(tutorial, "paused", true)

            // Click somewhere to make it continue
            mouseClick(root, root.width / 2, root.height /2)
            tryCompare(tutorial, "paused", false)

            // Verify that the touchpad does NOT accept input while the tutorial is running
            mouseClick(root, root.width / 2, root.height /2)
            compare(updateSpy.count, 0)

            // Wait for it to finish
            tryCompare(tutorial, "running", false, 60000)

            // Make sure after the tutorial, all the visible states are proper
            tryCompare(oskButton, "visible", true)
            tryCompare(leftButton, "visible", true)
            tryCompare(rightButton, "visible", true)

            tryCompare(tutorialFinger1, "visible", false)
            tryCompare(tutorialFinger2, "visible", false)
            tryCompare(tutorialImage, "visible", false)
            tryCompare(tutorialLabel, "visible", false)
        }

    }
}
