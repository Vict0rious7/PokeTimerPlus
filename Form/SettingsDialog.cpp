/*
 * This file is part of PokeTimerPlus
 */

#include "SettingsDialog.hpp"

#include "TimerController.hpp"
#include <Core/Audio/AudioEngine.hpp>
#include <PokePlusUi/Widgets.hpp>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>

Audio::Sound loadSound(const QString &name)
{
    QFile f(QStringLiteral(":/sounds/%1.wav").arg(name.toLower()));
    if (!f.open(QIODevice::ReadOnly))
    {
        f.setFileName(QStringLiteral(":/sounds/beep.wav"));
        if (!f.open(QIODevice::ReadOnly))
        {
            return { };
        }
    }
    QByteArray b = f.readAll();
    return Audio::parseWav(std::vector<unsigned char>(b.begin(), b.end()));
}

AppSettings AppSettings::load()
{
    QSettings s;
    AppSettings a;
    a.beepCount = std::clamp(s.value("beeps/count", a.beepCount).toInt(), 1, 20);
    a.beepIntervalMs = std::clamp(s.value("beeps/interval", a.beepIntervalMs).toInt(), 50, 5000);
    a.sound = s.value("beeps/sound", a.sound).toString();
    a.audio = s.value("beeps/audio", a.audio).toBool();
    a.visual = s.value("beeps/visual", a.visual).toBool();
    a.precisionCalibration = s.value("timer/precisionCalibration", a.precisionCalibration).toBool();
    a.minimumLengthSeconds = std::clamp(s.value("timer/minimumLength", a.minimumLengthSeconds).toInt(), 1, 60);
    a.preTimer = s.value("timer/preTimer", a.preTimer).toBool();
    a.preTimerMs = std::clamp(s.value("timer/preTimerMs", a.preTimerMs).toInt(), 1, 600000);
    a.output = s.value("output", a.output).toString();
    a.theme = s.value("style", a.theme).toString(); // same key as PokeFinder
    return a;
}

void AppSettings::save() const
{
    QSettings s;
    s.setValue("beeps/count", beepCount);
    s.setValue("beeps/interval", beepIntervalMs);
    s.setValue("beeps/sound", sound);
    s.setValue("beeps/audio", audio);
    s.setValue("beeps/visual", visual);
    s.setValue("timer/precisionCalibration", precisionCalibration);
    s.setValue("timer/minimumLength", minimumLengthSeconds);
    s.setValue("timer/preTimer", preTimer);
    s.setValue("timer/preTimerMs", preTimerMs);
    s.setValue("output", output);
    s.setValue("style", theme);
}

namespace
{
    // A section title between the form's rows (Beeps, Timer, Output).
    QLabel *section(const QString &text)
    {
        auto *l = new QLabel(text);
        QFont f = l->font();
        f.setBold(true);
        l->setFont(f);
        l->setContentsMargins(0, 6, 0, 0);
        return l;
    }
}

SettingsDialog::SettingsDialog(const AppSettings &settings, TimerController *controller, QWidget *parent) :
    PokePlus::SettingsDialog(settings.theme, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation), parent),
    base_(settings),
    controller_(controller)
{
    count_ = new QSpinBox;
    count_->setRange(1, 20);
    count_->setValue(settings.beepCount);
    interval_ = new QSpinBox;
    interval_->setRange(50, 5000);
    interval_->setSuffix(tr(" ms"));
    interval_->setValue(settings.beepIntervalMs);
    sound_ = new QComboBox;
    for (const char *s : { "beep", "ding", "pop", "tick" })
    {
        QString n = QString::fromLatin1(s);
        sound_->addItem(n.left(1).toUpper() + n.mid(1), n);
    }
    sound_->setCurrentIndex(std::max(0, sound_->findData(settings.sound)));
    audio_ = new QCheckBox(tr("Sound"));
    audio_->setChecked(settings.audio);
    visual_ = new QCheckBox(tr("Flash"));
    visual_->setChecked(settings.visual);
    auto *cues = new QHBoxLayout;
    cues->addWidget(audio_);
    cues->addWidget(visual_);
    cues->addStretch();
    auto *cuesRow = new QWidget;
    cuesRow->setLayout(cues);
    cues->setContentsMargins(0, 0, 0, 0);
    auto *test = new QPushButton(tr("Test"));
    auto *testRow = new QHBoxLayout;
    testRow->setContentsMargins(0, 0, 0, 0);
    testRow->addWidget(test);
    testRow->addStretch();
    auto *testWidget = new QWidget;
    testWidget->setLayout(testRow);
    addRow(section(tr("Beeps")));
    addRow(tr("Beeps per target"), count_);
    addRow(tr("Interval"), interval_);
    addRow(tr("Sound"), sound_);
    addRow(tr("Cues"), cuesRow);
    addRow(QString(), testWidget);

    precision_ = new QCheckBox(tr("Precision calibration (Gen 5 calibrations in ms instead of delays)"));
    precision_->setChecked(settings.precisionCalibration);
    minimumLength_ = new QSpinBox;
    minimumLength_->setRange(1, 60);
    minimumLength_->setSuffix(tr(" s"));
    minimumLength_->setValue(settings.minimumLengthSeconds);
    minimumLength_->setToolTip(tr("Gen 4/5: a first phase shorter than this gets a minute added, as in EonTimer."));
    preTimer_ = new QCheckBox(tr("Pre-timer"));
    preTimer_->setChecked(settings.preTimer);
    preTimer_->setToolTip(tr("A countdown before every timer but XY TID: reset or confirm the clock on its last beep."));
    preTimerMs_ = new QSpinBox;
    preTimerMs_->setRange(1, 600000);
    preTimerMs_->setSuffix(tr(" ms"));
    preTimerMs_->setValue(settings.preTimerMs);
    preTimerMs_->setEnabled(settings.preTimer);
    preTimerMs_->setToolTip(preTimer_->toolTip());
    connect(preTimer_, &QCheckBox::toggled, preTimerMs_, &QWidget::setEnabled);
    auto *preTimerRow = new QHBoxLayout;
    preTimerRow->setContentsMargins(0, 0, 0, 0);
    preTimerRow->addWidget(preTimer_);
    preTimerRow->addWidget(preTimerMs_);
    preTimerRow->addStretch();
    // Off or on, and what each means: the guide's pre-timer section.
    preTimerRow->addWidget(
        PokePlus::guideLink(QStringLiteral("https://vict0rious7.github.io/pokeguideplus/timers-and-calibration/#pre-timer")));
    auto *preTimerWidget = new QWidget;
    preTimerWidget->setLayout(preTimerRow);
    addRow(section(tr("Timer")));
    addRow(QString(), preTimerWidget);
    addRow(QString(), precision_);
    addRow(tr("Minimum length"), minimumLength_);

    output_ = new QComboBox;
    output_->addItem(tr("System default"), QString());
    for (const auto &d : AudioEngine::outputs())
    {
        output_->addItem(QString::fromStdString(d.name), QString::fromStdString(d.name));
    }
    int oi = output_->findData(settings.output);
    if (oi < 0 && !settings.output.isEmpty())
    {
        output_->addItem(tr("%1 (not connected)").arg(settings.output), settings.output);
        oi = output_->count() - 1;
    }
    output_->setCurrentIndex(std::max(0, oi));
    addRow(section(tr("Output")));
    addRow(tr("Output"), output_);

    connect(test, &QPushButton::clicked, this, [this] {
        if (controller_)
        {
            controller_->setSound(loadSound(sound_->currentData().toString()));
            controller_->setBeeps(count_->value(), interval_->value());
            controller_->testBeeps();
        }
    });
}

AppSettings SettingsDialog::settings() const
{
    AppSettings a = base_;
    a.beepCount = count_->value();
    a.beepIntervalMs = interval_->value();
    a.sound = sound_->currentData().toString();
    a.audio = audio_->isChecked();
    a.visual = visual_->isChecked();
    a.precisionCalibration = precision_->isChecked();
    a.minimumLengthSeconds = minimumLength_->value();
    a.preTimer = preTimer_->isChecked();
    a.preTimerMs = preTimerMs_->value();
    a.output = output_->currentData().toString();
    a.theme = theme();
    return a;
}
