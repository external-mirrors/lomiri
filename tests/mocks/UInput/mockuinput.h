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


#ifndef MOCKUINPUT_H
#define MOCKUINPUT_H

#include <QObject>
#include <QVariantList>

class MockUInput : public QObject
{
    Q_OBJECT

public:
    explicit MockUInput(QObject *parent = nullptr);

    Q_INVOKABLE void createTouchpad(qreal width, qreal height, qreal pixelsPerMm);
    Q_INVOKABLE void removeTouchpad();
    Q_INVOKABLE void updateTouchpad(const QVariantList &touchPoints, bool leftPressed, bool rightPressed);

Q_SIGNALS:
    // for testing
    void touchpadCreated(qreal width, qreal height, qreal pixelsPerMm);
    void touchpadRemoved();
    void touchpadUpdated(const QVariantList &touchPoints, bool leftPressed, bool rightPressed);

private:
    bool m_touchpadCreated = false;
};

#endif // MOCKUINPUT_H
