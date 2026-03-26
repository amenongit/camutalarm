/*
Camutalarm - a barebones alarm: gets frames from local (web)camera and plays
sound when difference between last frame and base frame exceeds threshold
(kind of motion detection) or camera becomes disconnected.

Copyright (c) 2025-2026 Ame🇺🇦Non (github.com/amenongit)

Camutalarm is free software: you can redistribute it and/or
modify it under the terms of the GNU GeneralPublic License
as published by the Free Software Foundation, either version 3
of the License, or (at your option) any later version.

Camutalarm is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Camutalarm. If not, see https://www.gnu.org/licenses/.
*/

#include "camutalarm.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(APP_NAME);
    QCoreApplication::setApplicationVersion(APP_VERSION);
    QCoreApplication::setOrganizationDomain(ORG_DOMAIN);
    QCoreApplication::setOrganizationName(ORG_NAME);

    QApplication::setStyle(APP_STYLE);

    QApplication qapp(argc, argv);

    Camutalarm wnd;
    wnd.show();

    return qapp.exec();
}
