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
#include "ui_camutalarm.h"

#include <QCamera>
#include <QCameraDevice>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QSettings>

inline unsigned int uabs(unsigned int a, unsigned int b) {
    return ((a >= b) ? a - b : b - a);
}

inline unsigned int colorDifference(QRgb c1, QRgb c2) {
    return uabs(c1 & 0xFF, c2 & 0xFF) + uabs((c1 >> 8) & 0xFF, (c2 >> 8) & 0xFF) + uabs((c1 >> 0x10) & 0xFF, (c2 >> 0x10) & 0xFF);
}

Camutalarm::Camutalarm(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Camutalarm)
{
    ui->setupUi(this);

    this->appendLog("Starting...");

    ui->lblAbout->setText(QString("v") + QString(APP_VERSION) + " (" + QString(APP_DATE) + ") © " + QString(ORG_NAME) + " (" + QString(ORG_DOMAIN) + "), " + QString(APP_LICENSE));
    ui->lblAbout->setToolTip(QString(ORG_DOMAIN) + "/" + QString(APP_NAME).toLower());

    this->fWidth = ui->lblFrame->width();
    this->fHeight = ui->lblFrame->height();

    this->frameBase = new QImage(this->fWidth, this->fHeight, QImage::Format_RGB32);
    this->frameBase->fill(0);

    this->frameRendered = new QImage(this->fWidth, this->fHeight, QImage::Format_RGB32);
    this->frameRendered->fill(0);

    this->cameraDevices = QMediaDevices::videoInputs();
    for (auto &camDev : this->cameraDevices) {
        ui->cmbCamera->addItem(camDev.description());
    }

    if (this->cameraDevices.count() > 0) {
        this->changeCamera(0);
    }

    this->captureSession.setCamera(&this->camera);
    this->captureSession.setVideoOutput(&this->videoSink);

    this->nCamLoss = 0;

    this->camera.start();

    this->timer.setInterval(DEF_CAM_LOSS_TIMEOUT);

    ui->btnToggleAlarm->setFocus();

    // this->audioOutput.setVolume(1); // 1 is default already
    this->mediaPlayer.setAudioOutput(&this->audioOutput);
    // this->setSoundFile(DEF_SOUND_FILE_PATH);

    this->toggledAlarm();

    connect(&this->videoSink, &QVideoSink::videoFrameChanged, this, &Camutalarm::getNewFrame);
    connect(ui->btnToggleAlarm, &QPushButton::toggled, this, &Camutalarm::toggledAlarm);
    connect(ui->prbDifference, &QProgressBar::valueChanged, this, &Camutalarm::changedDifference);
    connect(ui->sldThreshold, &QSlider::valueChanged, this, &Camutalarm::changedThreshold);
    connect(ui->sldThreshold, &QSlider::sliderReleased, this, &Camutalarm::released_ThresholdSlider);
    connect(ui->cmbCamera, &QComboBox::currentIndexChanged, this, &Camutalarm::changeCamera);    
    connect(ui->rdbDispBase, &QRadioButton::toggled, this, &Camutalarm::toggledRenderBase);
    connect(ui->rdbDispLast, &QRadioButton::toggled, this, &Camutalarm::toggledRenderLast);
    connect(ui->rdbDispDiff, &QRadioButton::toggled, this, &Camutalarm::toggledRenderDiff);
    connect(ui->btnSoundFile, &QPushButton::clicked, this, &Camutalarm::selectSoundFile);
    connect(&this->timer, &QTimer::timeout, this, &Camutalarm::timeoutedCam);

    this->timer.start();

    this->loadSettings();

    this->appendLog("Started");
}

Camutalarm::~Camutalarm()
{
    this->saveSettings();

    this->timer.stop();

    this->camera.stop();

    delete this->frameRendered;
    delete this->frameBase;
    delete ui;
}

void Camutalarm::getNewFrame(const QVideoFrame &frame) {
    auto img = frame.toImage().scaled(QSize(this->fWidth, this->fHeight), Qt::AspectRatioMode::KeepAspectRatio);

    auto iw = img.width();
    auto ih = img.height();
    auto dcx = (this->fWidth - iw) >> 1;
    auto dcy = (this->fHeight - ih) >> 1;

    if (!ui->btnToggleAlarm->isChecked()) {
        for (auto iy = 0; iy < ih; iy++) {
            auto y = dcy + iy;
            for (auto ix = 0; ix < iw; ix++) {
                this->frameBase->setPixel(dcx + ix, y, img.pixel(ix, iy));
            }
        }
    }

    int difference = 0;
    int d;

    unsigned int basePixel;
    unsigned int newPixel;

    if (ui->rdbDispBase->isChecked()) {
        for (auto iy = 0; iy < ih; iy++) {
            auto y = dcy + iy;
            for (auto ix = 0; ix < iw; ix++) {
                basePixel = this->frameBase->pixel(dcx + ix, y);
                newPixel = img.pixel(ix, iy);
                difference += colorDifference(basePixel, newPixel);
                this->frameRendered->setPixel(dcx + ix, y, basePixel);
            }
        }
    } else if (ui->rdbDispLast->isChecked()) {
        for (auto iy = 0; iy < ih; iy++) {
            auto y = dcy + iy;
            for (auto ix = 0; ix < iw; ix++) {
                basePixel = this->frameBase->pixel(dcx + ix, y);
                newPixel = img.pixel(ix, iy);
                difference += colorDifference(basePixel, newPixel);
                this->frameRendered->setPixel(dcx + ix, y, newPixel);
            }
        }
    } else if (ui->rdbDispDiff->isChecked()) {
        for (auto iy = 0; iy < ih; iy++) {
            auto y = dcy + iy;
            for (auto ix = 0; ix < iw; ix++) {
                basePixel = this->frameBase->pixel(dcx + ix, y);
                newPixel = img.pixel(ix, iy);
                d = colorDifference(basePixel, newPixel);
                difference += d;
                d = (d * 341) >> 10; // [(2^10) / 3], fixed-point division by 3
                this->frameRendered->setPixel(dcx + ix, y, d | (d << 8) | (d << 0x10));
            }
        }
    }

    difference /= ih * iw * 3; // 3 channels
    ui->prbDifference->setValue(difference);

    if (ui->btnToggleAlarm->isChecked()) {
        if (difference > ui->sldThreshold->value()) {
            this->appendLog("ALARM: MOTION");
            ui->btnToggleAlarm->toggle();
            this->mediaPlayer.play();  
        }
    }

    auto pixmap = QPixmap::fromImage(*this->frameRendered);
    ui->lblFrame->setPixmap(pixmap);

    this->setSoundCaption();

    this->nCamLoss = 0;
}

void Camutalarm::toggledAlarm()
{
    if (this->mediaPlayer.isPlaying()) {
        this->mediaPlayer.stop();
    }

    this->nCamLoss = 0;

    if (ui->btnToggleAlarm->isChecked()) {
        ui->btnToggleAlarm->setText("👁 👁 👁 👁 👁 👁 👁");
        ui->btnToggleAlarm->setStyleSheet("background-color: red;");
        ui->lblFrame->setStyleSheet("border: 3px solid red;");
        this->appendLog("Set alarm");
    } else {
        ui->btnToggleAlarm->setText("―  ―  ―  ―  ―  ―  ―");
        ui->btnToggleAlarm->setStyleSheet("background-color: green;");
        ui->lblFrame->setStyleSheet("border: 3px solid green;");
        this->appendLog("Unset alarm");
    }
}

void Camutalarm::changedDifference(int value) {
    ui->lblDifference->setText(QString::number(value));
}

void Camutalarm::changedThreshold(int value) {
    ui->lblThreshold->setText(QString::number(value));
}

void Camutalarm::released_ThresholdSlider() {
    this->appendLog(QString("Set threshold to ") + QString::number(ui->sldThreshold->value()));
}

void Camutalarm::changeCamera(int index) {
    this->camera.setCameraDevice(this->cameraDevices[index]);
    this->nCamLoss = 0;
    if (ui->btnToggleAlarm->isChecked()) {
        ui->btnToggleAlarm->toggle();
    }
    this->appendLog(QString("Set camera to ") + this->cameraDevices[index].description());
}

void Camutalarm::timeoutedCam() {
    this->nCamLoss++;
    if (this->nCamLoss == 2) {
        this->appendLog(QString("Lost camera"));
        if (ui->btnToggleAlarm->isChecked()) {
            this->appendLog("ALARM: LOSS");
            ui->btnToggleAlarm->toggle();
            ui->btnToggleAlarm->setText("?    ?    ?    ?    ?    ?    ?");
            ui->btnToggleAlarm->setStyleSheet("background-color: yellow;");
            ui->lblFrame->setStyleSheet("border: 3px solid yellow;");
            this->mediaPlayer.play();
        }
    }
    this->setSoundCaption();
}

void Camutalarm::toggledRenderBase(bool checked) {
    if (checked) {
        this->appendLog("Set display mode to Base");
    }
}

void Camutalarm::toggledRenderLast(bool checked) {
    if (checked) {
        this->appendLog("Set display mode to Last");
    }
}

void Camutalarm::toggledRenderDiff(bool checked) {
    if (checked) {
        this->appendLog("Set display mode to Difference");
    }
}

void Camutalarm::selectSoundFile() {
    auto filePath = QFileDialog::getOpenFileName(this, "Open Audio File", this->mediaPlayer.source().toLocalFile(), "Audio (*.ogg *.flac *.mp3 *.wav)");
    if (!filePath.isEmpty()) {
        this->setSoundFile(filePath);
    }
}

void Camutalarm::setSoundCaption() {
    QString alarmBraces = this->mediaPlayer.isPlaying() ? " 🔊 " : " 🔈 ";
    ui->btnSoundFile->setText(alarmBraces + QFileInfo(this->mediaPlayer.source().toLocalFile()).fileName() + alarmBraces);
}

void Camutalarm::setSoundFile(const QString& filePath) {
    if (this->mediaPlayer.isPlaying()) {
        this->mediaPlayer.stop();
    }
    this->mediaPlayer.setSource(QUrl::fromLocalFile(filePath));
    this->setSoundCaption();
    this->appendLog(QString("Set sound file to ") + filePath);
}

void Camutalarm::saveSettings() {
    QSettings settings;
    settings.setValue("threshold", ui->sldThreshold->value());
    settings.setValue("camera_description", ui->cmbCamera->currentText());
    settings.setValue("sound_file_path", this->mediaPlayer.source().toLocalFile());
}

void Camutalarm::loadSettings() {
    QSettings settings;
    ui->sldThreshold->setValue(settings.value("threshold", DEF_THRESHOLD).toInt());
    auto camera_description = settings.value("camera_description", "").toString();
    for (auto i = 0; i < ui->cmbCamera->count(); i++) {
        if (ui->cmbCamera->itemText(i) == camera_description) {
            ui->cmbCamera->setCurrentIndex(i);
            break;
        }
    }
    auto sound_file_path = settings.value("sound_file_path", DEF_SOUND_FILE_PATH).toString();
    if ((!sound_file_path.isEmpty()) && QFile::exists(sound_file_path)) {
        this->setSoundFile(sound_file_path);
    }
}

void Camutalarm::appendLog(QString eventext) {
    ui->pteLog->appendPlainText(QDateTime::currentDateTime().toString("[yyyy.MM.dd hh:mm:ss.zzz] ") + eventext);
}
