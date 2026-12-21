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


#ifndef UINPUT_H
#define UINPUT_H

#include <QObject>
#include <QVariantList>

#include <array>
#include <cstdint>
#include <libevdev/libevdev-uinput.h>

class UInput : public QObject
{
    Q_OBJECT

public:
    explicit UInput(QObject *parent = nullptr);
    ~UInput();

    Q_INVOKABLE void createTouchpad(qreal width, qreal height, qreal pixelsPerMm);
    Q_INVOKABLE void removeTouchpad();
    Q_INVOKABLE void updateTouchpad(const QVariantList &touchPoints, bool leftPressed, bool rightPressed);

    // Uinput allows reporting a "quint-tap" (I dare you!),
    // so that's where we'll set the limit.
    static const int maxTouchPoints = 5;
    // This needs to be an int, so make the virtual touchpad density
    // independent of screen density to reduce rounding errors.
    static const int unitsPerMm = 40;

private:
    static libevdev_uinput *createDevice(int maxX, int maxY);
    void writeEvent(int type, int code, int value);

    libevdev_uinput *m_device = nullptr;
    qreal m_unitsPerPixel = 1;
    int m_maxX = 0;
    int m_maxY = 0;
    int m_fingerCount = 0;
    bool m_leftPressed = false;
    bool m_rightPressed = false;
    std::uint16_t m_nextTrackingId = 0;
    std::array<int, maxTouchPoints> m_trackingIds;
};

#endif // UINPUT_H
