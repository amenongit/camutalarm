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

#ifndef CAMUTALARM_H
#define CAMUTALARM_H

#include <QAudioOutput>
#include <QCamera>
#include <QCameraDevice>
#include <QList>
#include <QMainWindow>
#include <QMediaCaptureSession>
#include <QMediaPlayer>
#include <QTimer>
#include <QVideoSink>

#define APP_NAME    ("Camutalarm")
#define APP_VERSION ("0.100.0")
#define APP_DATE    ("2026.01.04")
#define APP_LICENSE ("GPLv3+")
#define ORG_DOMAIN  ("github.com/amenongit")
#define ORG_NAME    ("Ame🇺🇦Non")

#define APP_STYLE   ("fusion")

#define DEF_SOUND_FILE_PATH ("./sounds/alarm.ogg")
#define DEF_THRESHOLD (20)
#define DEF_CAM_LOSS_TIMEOUT (7000)

inline unsigned int uabs(unsigned int a, unsigned int b);
inline unsigned int colorDifference(QRgb c1, QRgb c2);

QT_BEGIN_NAMESPACE
namespace Ui {
class Camutalarm;
}
QT_END_NAMESPACE

class Camutalarm : public QMainWindow
{
    Q_OBJECT

public:
    Camutalarm(QWidget *parent = nullptr);
    ~Camutalarm();

private slots:
    void changeCamera(int index);
    void changedDifference(int value);
    void changedThreshold(int value);
    void getNewFrame(const QVideoFrame &frame);
    void released_ThresholdSlider();
    void selectSoundFile();
    void timeoutedCam();
    void toggledAlarm();
    void toggledRenderBase(bool checked);
    void toggledRenderLast(bool checked);
    void toggledRenderDiff(bool checked);

private:
    Ui::Camutalarm *ui;

    int fWidth;
    int fHeight;

    int nCamLoss;

    QImage* frameBase;
    QImage* frameRendered;

    QList<QCameraDevice> cameraDevices;

    QAudioOutput audioOutput;
    QCamera camera;
    QMediaCaptureSession captureSession;
    QMediaPlayer mediaPlayer;
    QVideoSink videoSink;

    QTimer timer;

    void setSoundCaption();
    void setSoundFile(const QString& filePath);
    void saveSettings();
    void loadSettings();
    void appendLog(QString eventext);

};
#endif // CAMUTALARM_H
