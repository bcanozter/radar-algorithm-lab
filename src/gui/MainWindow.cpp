#include "MainWindow.h"

#include <QAction>
#include <QDateTime>
#include <QDebug>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLCDNumber>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

#include <bitset>

#include "../core/SerialPort.h"
#include "../core/utils.h"
#include "ConfigPanel.h"
#include "ConnectDialog.h"
#include "DeviceStatsPanel.h"
#include "LogView.h"
#include "RangeDopplerHeatmap.h"
#include "RangeProfileChart.h"
#include "ReplayBar.h"
#include "ScatterPlot2D.h"
#include "VitalSignsRangeProfileChart.h"
#include "WaveformChart.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  setWindowTitle(tr("Radar Algorithm Lab"));
  resize(1500, 820);
  configPanel_ = new ConfigPanel(this);
  logView_ = new LogView(this);
  configPort_.setLogView(logView_);

  rangeProfileChart_ = new RangeProfileChart(this);
  scatterPlot2D_ = new ScatterPlot2D(this);
  deviceStatsPanel_ = new DeviceStatsPanel(this);
  rangeDopplerHeatmap_ = new RangeDopplerHeatmap(this);
  BreathingWfmPlot_ = new WaveformChart(tr("Breathing Waveform"),
                                        tr("Phase (radians)"), this);
  heartWfmPlot_ = new WaveformChart(tr("Heart Waveform"),
                                    tr("Phase (Radians)"), this);
  plot_RangeProfile_ = new VitalSignsRangeProfileChart(this);

  lcdNumber_Breathingrate_ = new QLCDNumber(3, this);
  lcdNumber_Breathingrate_->setSegmentStyle(QLCDNumber::Flat);
  lcdNumber_Breathingrate_->setAutoFillBackground(true);
  lcdNumber_Breathingrate_->setMinimumHeight(60);
  QPalette lcdpaletteBreathing = lcdNumber_Breathingrate_->palette();
  lcdpaletteBreathing.setColor(QPalette::WindowText, Qt::black);
  lcdNumber_Breathingrate_->setPalette(lcdpaletteBreathing);

  lcdNumber_HeartRate_ = new QLCDNumber(3, this);
  lcdNumber_HeartRate_->setSegmentStyle(QLCDNumber::Flat);
  lcdNumber_HeartRate_->setAutoFillBackground(true);
  lcdNumber_HeartRate_->setMinimumHeight(60);
  QPalette lcdpaletteHeartRate = lcdNumber_HeartRate_->palette();
  lcdpaletteHeartRate.setColor(QPalette::WindowText, Qt::black);
  lcdNumber_HeartRate_->setPalette(lcdpaletteHeartRate);
  // test
  // const auto ports = getAvailablePorts();

  auto *configSplitter = new QSplitter(Qt::Horizontal, this);
  configSplitter->addWidget(configPanel_);
  configSplitter->addWidget(logView_);
  configSplitter->setStretchFactor(0, 3);
  configSplitter->setStretchFactor(1, 2);

  auto *visualizeSplitter = new QSplitter(Qt::Horizontal, this);
  visualizeSplitter->addWidget(rangeDopplerHeatmap_);
  visualizeSplitter->addWidget(rangeProfileChart_);
  visualizeSplitter->addWidget(scatterPlot2D_);
  visualizeSplitter->setStretchFactor(0, 1);
  visualizeSplitter->setStretchFactor(1, 1);
  visualizeSplitter->setStretchFactor(2, 1);
  visualizeSplitter->setSizes({500, 500, 500});

  auto *plotsSplitter = new QSplitter(Qt::Vertical, this);
  plotsSplitter->addWidget(visualizeSplitter);
  plotsSplitter->addWidget(deviceStatsPanel_);
  plotsSplitter->setStretchFactor(0, 4);
  plotsSplitter->setStretchFactor(1, 1);
  plotsSplitter->setSizes({600, 180});

  auto *ratesLayout = new QHBoxLayout;
  ratesLayout->addWidget(new QLabel(tr("Breathing Rate"), this));
  ratesLayout->addWidget(lcdNumber_Breathingrate_, 1);
  ratesLayout->addWidget(new QLabel(tr("Heart Rate"), this));
  ratesLayout->addWidget(lcdNumber_HeartRate_, 1);

  auto *waveformSplitter = new QSplitter(Qt::Horizontal, this);
  waveformSplitter->addWidget(BreathingWfmPlot_);
  waveformSplitter->addWidget(heartWfmPlot_);

  auto *vitalsSplitter = new QSplitter(Qt::Vertical, this);
  vitalsSplitter->addWidget(waveformSplitter);
  vitalsSplitter->addWidget(plot_RangeProfile_);

  auto *vitalsWidget = new QWidget(this);
  auto *vitalsLayout = new QVBoxLayout(vitalsWidget);
  vitalsLayout->addLayout(ratesLayout);
  vitalsLayout->addWidget(vitalsSplitter, 1);

  auto *tabs = new QTabWidget(this);
  tabs->addTab(configSplitter, tr("Config"));
  tabs->addTab(plotsSplitter, tr("OOB"));
  tabs->addTab(vitalsWidget, tr("Vitals"));
  setCentralWidget(tabs);

  connectAction_ = new QAction(tr("Connect"), this);
  disconnectAction_ = new QAction(tr("Disconnect"), this);
  disconnectAction_->setEnabled(false);
  connect(connectAction_, &QAction::triggered, this,
          &MainWindow::handleConnect_);
  connect(disconnectAction_, &QAction::triggered, this,
          &MainWindow::handleDisconnect_);

  recordAction_ = new QAction(tr("Record"), this);
  recordAction_->setCheckable(true);
  recordAction_->setEnabled(false);
  loadRecordingAction_ = new QAction(tr("Load Recording"), this);
  connect(recordAction_, &QAction::triggered, this, &MainWindow::handleRecord_);
  connect(loadRecordingAction_, &QAction::triggered, this,
          &MainWindow::handleLoadRecording_);

  QToolBar *toolbar = addToolBar(tr("Connection"));
  toolbar->addAction(connectAction_);
  toolbar->addAction(disconnectAction_);
  toolbar->addSeparator();
  toolbar->addAction(recordAction_);
  toolbar->addAction(loadRecordingAction_);

  QToolBar *replayToolbar = addToolBar(tr("Replay"));
  replayToolbar->addWidget(new ReplayBar(&recording_, this));

  recordingLabel_ = new QLabel(this);
  recordingLabel_->setStyleSheet("color: red; font-weight: bold;");
  recordingLabel_->hide();
  statusBar()->addPermanentWidget(recordingLabel_);
  recordingStatusTimer_.setInterval(1000);
  connect(&recordingStatusTimer_, &QTimer::timeout, this,
          &MainWindow::updateRecordingStatus_);

  connect(configPanel_, &ConfigPanel::sendConfigRequested, this,
          &MainWindow::onSendConfigRequested);
  connect(configPanel_, &ConfigPanel::startSensorRequested, this,
          &MainWindow::onStartSensorRequested);
  connect(configPanel_, &ConfigPanel::stopSensorRequested, this,
          &MainWindow::onStopSensorRequested);
  connect(configPanel_, &ConfigPanel::firmwareChanged, this,
          [this](Firmware firmware) {
            firmware_ = firmware;
            dataPort_.setFirmware(firmware);
            recording_.setFirmware(firmware);
          });

  // incoming data

  connect(&dataPort_, &DataPort::frameReceived, this,
          &MainWindow::handleIncomingFrame);
  connect(&dataPort_, &DataPort::frameReceived, &recording_,
          &Recording::writeFrame);
  connect(&recording_, &Recording::frameReceived, this,
          &MainWindow::handleIncomingFrame);
}

void MainWindow::handleConnect_() {
  ConnectDialog dialog(this);
  if (dialog.exec() != QDialog::Accepted) {
    return;
  }

  const QString newConfigPortAddr = dialog.getConfigPortAddress();
  const QString newDataPortAddr = dialog.getDataPortAddress();
  if (newConfigPortAddr.isEmpty() || newDataPortAddr.isEmpty()) {
    return;
  }
  if (newConfigPortAddr == newDataPortAddr) {
    qWarning() << "Config Port and Data Port cannot be the same";
    return;
  }

  QString error;
  if (!configPort_.connectPort(newConfigPortAddr,
                               dialog.getConfigPortBaudRate(), error)) {
    qWarning() << "Unable to connect to config port(" << newConfigPortAddr
               << ")";
    return;
  }
  if (!dataPort_.connectPort(newDataPortAddr, dialog.getDataPortBaudRate(),
                             error)) {

    qWarning() << "Unable to connect to data port(" << newDataPortAddr << ")";
    configPort_.disconnectPort();
    return;
  }

  currentConfigPortAddr = newConfigPortAddr;
  currentDataPortAddr = newDataPortAddr;

  // live data and replay both feed the same plots
  recording_.unload();

  connectAction_->setEnabled(false);
  disconnectAction_->setEnabled(true);
  recordAction_->setEnabled(true);
  loadRecordingAction_->setEnabled(false);
}

void MainWindow::handleDisconnect_() {
  recording_.stopRecording();
  dataPort_.disconnectPort();
  configPort_.disconnectPort();
  connectAction_->setEnabled(true);
  disconnectAction_->setEnabled(false);
  recordAction_->setEnabled(false);
  loadRecordingAction_->setEnabled(true);
  updateRecordingUi_();
}

void MainWindow::handleRecord_(bool checked) {
  if (checked) {
    startRecording_();
  } else {
    recording_.stopRecording();
    qInfo() << "Recording stopped";
  }
  updateRecordingUi_();
}

void MainWindow::startRecording_() {
  const QString defaultName =
      "recording_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") +
      ".bin";
  QString path = QFileDialog::getSaveFileName(
      this, tr("Save Recording"), defaultName, tr("Recordings (*.bin)"));
  if (path.isEmpty()) {
    return;
  }
  if (!path.endsWith(".bin")) {
    path += ".bin";
  }

  QString error;
  if (!recording_.startRecording(path, lastCfgLines_, error)) {
    qWarning() << "Unable to start recording:" << error;
    return;
  }
  qInfo() << "Recording to" << path;
}

// Keep the Record button and the status bar in sync with the recording.
void MainWindow::updateRecordingUi_() {
  const bool recording = recording_.isRecording();
  recordAction_->setChecked(recording);
  recordAction_->setText(recording ? tr("Stop Recording") : tr("Record"));
  recordingLabel_->setVisible(recording);
  if (recording) {
    updateRecordingStatus_();
    recordingStatusTimer_.start();
  } else {
    recordingStatusTimer_.stop();
  }
}

void MainWindow::updateRecordingStatus_() {
  const qint64 seconds = recording_.elapsedMs() / 1000;
  const double megabytes = recording_.bytesWritten() / (1024.0 * 1024.0);
  recordingLabel_->setText(QString("* REC  %1:%2  ·  %3 MB  ·  %4")
                               .arg(seconds / 60, 2, 10, QChar('0'))
                               .arg(seconds % 60, 2, 10, QChar('0'))
                               .arg(megabytes, 0, 'f', 1)
                               .arg(QFileInfo(recording_.path()).fileName()));
}

void MainWindow::handleLoadRecording_() {
  const QString path = QFileDialog::getOpenFileName(
      this, tr("Load Recording"), QString(), tr("Recordings (*.bin)"));
  if (path.isEmpty()) {
    return;
  }

  QString error;
  if (!recording_.load(path, error)) {
    qWarning() << "Unable to load recording:" << error;
    return;
  }
  if (recording_.cfgLines().isEmpty()) {
    qWarning() << "No .cfg found next to the recording, plot ranges may be off";
  } else {
    updateRadarConfigFromCfg_(recording_.cfgLines());
  }
  qInfo() << "Loaded recording" << path << "with" << recording_.frameCount()
          << "frames";
  recording_.seek(0);
}

void MainWindow::onSendConfigRequested(const QStringList &lines) {
  lastCfgLines_ = lines;
  updateRadarConfigFromCfg_(lines);
  configPort_.sendConfigFile(lines);
}

void MainWindow::onStartSensorRequested() {
  configPort_.sendCommand("sensorStart 0");
}

void MainWindow::onStopSensorRequested() {
  configPort_.sendCommand("sensorStop");
}

void MainWindow::handleIncomingFrame(const Frame &frame) {
  if (firmware_ == Firmware::OutOfBox) {
    rangeProfileChart_->updateProfile(frame.rangeProfile);
    scatterPlot2D_->updatePoints(frame.points);
    deviceStatsPanel_->updateFrame(frame);
  }
  if (firmware_ == Firmware::VitalSigns) {
    vitalSignsData_.update(frame.vitalSignsStats, frame.rangeProfileCplx);

    QPalette lcdpaletteBreathing = lcdNumber_Breathingrate_->palette();
    lcdpaletteBreathing.setColor(QPalette::Window,
                                 vitalSignsData_.flag_Breathing ? Qt::white
                                                                    : Qt::red);
    lcdNumber_Breathingrate_->setPalette(lcdpaletteBreathing);
    lcdNumber_Breathingrate_->display(
        QString::number(vitalSignsData_.BreathingRate_Out, 'f', 0));

    QPalette lcdpaletteHeartRate = lcdNumber_HeartRate_->palette();
    lcdpaletteHeartRate.setColor(QPalette::Window,
                                 vitalSignsData_.flag_HeartRate ? Qt::white
                                                                    : Qt::red);
    lcdNumber_HeartRate_->setPalette(lcdpaletteHeartRate);
    lcdNumber_HeartRate_->display(
        QString::number(vitalSignsData_.heartRate_Out, 'f', 0));

    BreathingWfmPlot_->appendSample(
        frame.vitalSignsStats.outputFilterBreathOut);
    heartWfmPlot_->appendSample(
        vitalSignsData_.flag_HeartRate
            ? frame.vitalSignsStats.outputFilterHeartOut
            : 0.0f);
    plot_RangeProfile_->updateRangeProfile(frame.rangeProfileCplx,
                                           frame.vitalSignsStats);
  }
}

// mmwave sdk user guide explains these .cfg parameters
void MainWindow::updateRadarConfigFromCfg_(const QStringList &lines) {
  double startFreqGhz = 0.0;
  double idleTimeUs = 0.0;
  double rampEndTimeUs = 0.0;
  int numDopplerBins = 0;
  int numRxAntennas = 0;
  int numTxAntennas = 0;

  for (const QString &raw : lines) {
    const QString line = raw.trimmed();

    if (line.startsWith(QLatin1String("profileCfg"))) {
      const QStringList tokens = line.split(' ', Qt::SkipEmptyParts);
      if (tokens.size() < 12) {
        continue;
      }

      const double freqSlopeConst = tokens[8].toDouble(); // MHz/us
      const int numAdcSamples = tokens[10].toInt();
      const double digOutSampleRate = tokens[11].toDouble(); // ksps
      if (freqSlopeConst <= 0.0 || numAdcSamples <= 0 ||
          digOutSampleRate <= 0.0) {
        continue;
      }

      constexpr double kSpeedOfLight = 3.0e8; // m/s
      const double maxRange = (kSpeedOfLight * digOutSampleRate * 1e3) /
                              (2.0 * freqSlopeConst * 1e12);
      rangeProfileChart_->setMaxRange(maxRange);
      scatterPlot2D_->setMaxRange(maxRange);
      rangeDopplerHeatmap_->setMaxRange(maxRange);
      rangeDopplerHeatmap_->setRangeBins(numAdcSamples);

      int rangeFFTsize = 1;
      while (rangeFFTsize < numAdcSamples) {
        rangeFFTsize <<= 1;
      }
      plot_RangeProfile_->setRangeBinSize(maxRange / rangeFFTsize);

      startFreqGhz = tokens[2].toDouble();
      idleTimeUs = tokens[3].toDouble();
      rampEndTimeUs = tokens[5].toDouble();
    } else if (line.startsWith(QLatin1String("frameCfg"))) {
      const QStringList tokens = line.split(' ', Qt::SkipEmptyParts);
      if (tokens.size() < 6) {
        continue;
      }
      const int numLoops = tokens[3].toInt();
      if (numLoops <= 0) {
        continue;
      }
      rangeDopplerHeatmap_->setDopplerBins(numLoops);
      numDopplerBins = numLoops;
    } else if (line.startsWith(QLatin1String("channelCfg"))) {
      const QStringList tokens = line.split(' ', Qt::SkipEmptyParts);
      if (tokens.size() < 3) {
        continue;
      }

      const uint32_t rxChannelEn = tokens[1].toUInt(nullptr, 0);
      const uint32_t txChannelEn = tokens[2].toUInt(nullptr, 0);
      // 0x1111b = 15 -> 4 antennas
      numRxAntennas = std::bitset<4>(rxChannelEn).count();
      numTxAntennas = std::bitset<4>(txChannelEn).count();
      rangeProfileChart_->setAntennaCount(numRxAntennas, numTxAntennas);
      rangeDopplerHeatmap_->setAntennaCount(numRxAntennas, numTxAntennas);
    }
  }

  if (startFreqGhz > 0.0 && numDopplerBins > 0 && numTxAntennas > 0) {
    rangeDopplerHeatmap_->setDopplerResolution(
        dopplerResolutionMps(startFreqGhz, idleTimeUs, rampEndTimeUs,
                             numDopplerBins, numTxAntennas));
  }
}
