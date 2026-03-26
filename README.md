# Camutalarm

A barebones alarm: gets frames from local (web)camera and plays sound when difference between last frame and base frame exceeds threshold (kind of motion detection) or camera becomes disconnected. Built with [Qt](https://www.qt.io).

![screenshot](/images/screenshot.gif)

## Details

* Difference is averaged over all pixels of the frame; for each pixel, in turn, it is (|R<sub>i</sub> - r<sub>i</sub>| + |G<sub>i</sub> - g<sub>i</sub>| + |B<sub>i</sub> - b<sub>i</sub>|) / 3.

* "Base frame" is the one taken at the instant the alarm is set.

* When the alarm is triggered, it becomes unset.

* If set, alarm is also triggered when there are no new frames from camera for more than 7 sec.

* You can specify the threshold and the sound file to be played.

* Display base frame (0), last frame (T, default), or per-pixel difference (Δ).

* Persistent settings.

* Consumes a tiny fraction of resources, less than 5% of CPU load.

* Works completely offline.

* Wordless interface needs no translations, no betrayals.

## Yetanotherness

Nowadays such a program looks like it could have been written entirely by AI (LLM), but no. Would be better to think of it as a ~school~ kindergarten project, were it one.

Before adding functionality, — email notifications, remote access, you name it, — consider existing applications that have it all already: [Yawcam](https://yawcam.com), [Security Eye](https://www.security-eye-software.com), ...

## Icon

Original: https://shmector.com/free-vector/animals/snake_eye_icon/8-0-1264

## License

Camutalarm is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Camutalarm is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with Camutalarm. If not, see https://www.gnu.org/licenses/.
