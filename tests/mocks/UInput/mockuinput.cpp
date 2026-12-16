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


#include "mockuinput.h"

MockUInput::MockUInput(QObject *parent) :
    QObject(parent)
{
}

void MockUInput::createTouchpad(qreal width, qreal height, qreal pixelsPerMm)
{
    Q_EMIT touchpadCreated(width, height, pixelsPerMm);
    if (m_touchpadCreated) {
        removeTouchpad();
    }
    m_touchpadCreated = true;
}

void MockUInput::removeTouchpad()
{
    if (m_touchpadCreated) {
        m_touchpadCreated = false;
        Q_EMIT touchpadRemoved();
    }
}

void MockUInput::updateTouchpad(const QVariantList &touchPoints, bool leftPressed, bool rightPressed)
{
    if (m_touchpadCreated) {
        Q_EMIT touchpadUpdated(touchPoints, leftPressed, rightPressed);
    }
}
