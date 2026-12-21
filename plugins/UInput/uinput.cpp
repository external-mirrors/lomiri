/*
 * Copyright (C) 2015 Canonical Ltd.
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 3, as published
 * by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranties of
 * MERCHANTABILITY, SATISFACTORY QUALITY, or FITNESS FOR A PARTICULAR
 * PURPOSE.  See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "uinput.h"

#include <QDebug>
#include <QVariantMap>

#include <cstring>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <limits>
#include <utility>

UInput::UInput(QObject *parent) :
    QObject(parent)
{
}

UInput::~UInput()
{
    removeTouchpad();
}

void UInput::createTouchpad(qreal width, qreal height, qreal pixelsPerMm)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    if (pixelsPerMm <= 0) {
        // If we don't have a proper screen density (from an EDID),
        // assume roughly a non-high-res phone screen.
        pixelsPerMm = 10;
        qWarning() << "Virtual touchpad didn't get a usable screen density value";
    }

    const qreal unitsPerPixel = unitsPerMm / pixelsPerMm;
    const int maxX = qRound(width * unitsPerPixel);
    const int maxY = qRound(height * unitsPerPixel);

    libevdev_uinput *device = createDevice(maxX, maxY);
    if (!device) {
        return;
    }

    // createTouchpad() is also used for recreating the touchpad with new
    // dimensions, so if we created a virtual touchpad before, remove it.
    // Do that after creating the new one because Lomiri monitors the number
    // of input devices to set desktop/staged mode.
    removeTouchpad();

    m_device = device;
    m_unitsPerPixel = unitsPerPixel;
    m_maxX = maxX;
    m_maxY = maxY;
    m_fingerCount = 0;
    m_leftPressed = false;
    m_rightPressed = false;
    m_nextTrackingId = 0;
    m_trackingIds.fill(-1);
    qDebug() << "Virtual touchpad created:" << libevdev_uinput_get_devnode(device)
             << width << "x" << height << "px," << pixelsPerMm << "px/mm";
}

libevdev_uinput *UInput::createDevice(int maxX, int maxY)
{
    // Based on libinput's litest-device-generic-usb-touchpad.c
    libevdev *dev = libevdev_new();
    libevdev_set_name(dev, "lomiri-virtual-touchpad");
    libevdev_set_id_bustype(dev, BUS_USB);
    libevdev_set_id_version(dev, 1);
    libevdev_enable_property(dev, INPUT_PROP_POINTER);
    libevdev_enable_event_code(dev, EV_KEY, BTN_LEFT, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_RIGHT, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOUCH, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOOL_FINGER, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOOL_DOUBLETAP, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOOL_TRIPLETAP, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOOL_QUADTAP, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_TOOL_QUINTTAP, nullptr);

    // Configure range/resolution for the values we care about
    const std::pair<int, input_absinfo> axes[] = {
        // value, minimum, maximum, fuzz, flat, resolution
        {ABS_X, {0, 0, maxX, 0, 0, unitsPerMm}},
        {ABS_Y, {0, 0, maxY, 0, 0, unitsPerMm}},
        {ABS_MT_SLOT, {0, 0, maxTouchPoints - 1, 0, 0, 0}},
        {ABS_MT_POSITION_X, {0, 0, maxX, 0, 0, unitsPerMm}},
        {ABS_MT_POSITION_Y, {0, 0, maxY, 0, 0, unitsPerMm}},
        {ABS_MT_TRACKING_ID, {0, 0, std::numeric_limits<std::uint16_t>::max(), 0, 0, 0}},
    };
    for (const auto &[code, absinfo] : axes) {
        libevdev_enable_event_code(dev, EV_ABS, code, &absinfo);
    }

    libevdev_uinput *device = nullptr;
    const int err = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &device);
    libevdev_free(dev);
    if (err != 0) {
        qWarning() << "Virtual touchpad failed to create uinput device:" << strerror(-err);
        return nullptr;
    }
    return device;
}

void UInput::removeTouchpad()
{
    if (m_device) {
        libevdev_uinput_destroy(m_device);
        m_device = nullptr;
    }
}

void UInput::updateTouchpad(const QVariantList &touchPoints, bool leftPressed, bool rightPressed)
{
    if (!m_device) {
        return;
    }

    int fingerCount = 0;
    for (int i = 0; i < maxTouchPoints; ++i) {
        const QVariantMap point = touchPoints[i].toMap();
        writeEvent(EV_ABS, ABS_MT_SLOT, i);

        if (!point.value(QStringLiteral("pressed")).toBool()) {
            if (m_trackingIds[i] >= 0) {
                // This finger stopped touching
                writeEvent(EV_ABS, ABS_MT_TRACKING_ID, -1);
                m_trackingIds[i] = -1;
            }
            continue;
        }

        if (m_trackingIds[i] < 0) {
            // The finger just started touching and gets a new id
            m_trackingIds[i] = m_nextTrackingId++;
            writeEvent(EV_ABS, ABS_MT_TRACKING_ID, m_trackingIds[i]);
        }

        // Update the position in touchpad units
        const int x = qBound(0, qRound(point.value(QStringLiteral("x")).toReal() * m_unitsPerPixel), m_maxX);
        const int y = qBound(0, qRound(point.value(QStringLiteral("y")).toReal() * m_unitsPerPixel), m_maxY);

        writeEvent(EV_ABS, ABS_MT_POSITION_X, x);
        writeEvent(EV_ABS, ABS_MT_POSITION_Y, y);

        // Update the legacy position fields for the first finger
        if (fingerCount == 0) {
            writeEvent(EV_ABS, ABS_X, x);
            writeEvent(EV_ABS, ABS_Y, y);
        }
        ++fingerCount;
    }

    const int fingers[] = {BTN_TOOL_FINGER, BTN_TOOL_DOUBLETAP, BTN_TOOL_TRIPLETAP, BTN_TOOL_QUADTAP, BTN_TOOL_QUINTTAP};
    if (fingerCount != m_fingerCount) {
        if (fingerCount && !m_fingerCount) {
            // Started touching the touchpad
            writeEvent(EV_KEY, BTN_TOUCH, 1);
        }
        if (!fingerCount && m_fingerCount) {
            // Stopped touching the touchpad
            writeEvent(EV_KEY, BTN_TOUCH, 0);
        }
        if (m_fingerCount > 0) {
            // No longer having m_fingerCount fingers down
            writeEvent(EV_KEY, fingers[m_fingerCount - 1], 0);
        }
        if (fingerCount > 0) {
            // Now having fingerCount fingers down
            writeEvent(EV_KEY, fingers[fingerCount - 1], 1);
        }
        m_fingerCount = fingerCount;
    }

    if (leftPressed != m_leftPressed) {
        writeEvent(EV_KEY, BTN_LEFT, leftPressed);
        m_leftPressed = leftPressed;
    }
    if (rightPressed != m_rightPressed) {
        writeEvent(EV_KEY, BTN_RIGHT, rightPressed);
        m_rightPressed = rightPressed;
    }

    writeEvent(EV_SYN, SYN_REPORT, 0);
}

void UInput::writeEvent(int type, int code, int value)
{
    const int err = libevdev_uinput_write_event(m_device, type, code, value);
    if (err != 0) {
        qWarning() << "Virtual touchpad failed to write uinput event:" << strerror(-err);
    }
}
