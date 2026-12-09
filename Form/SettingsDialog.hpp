/*
 * This file is part of PokeTimerPlus
 * App settings: theme, beeps, timer options, output (QSettings), on the Poke*Plus Settings dialog (Theme first, Open
 * data folder last). Calibrations live elsewhere (CalibrationStore, "Save to profile").
 */

#ifndef SETTINGSDIALOG_HPP
#define SETTINGSDIALOG_HPP

#include <Core/Audio/Wav.hpp>
#include <PokePlusUi/SettingsDialog.hpp>

class QCheckBox;
class QComboBox;
class QSpinBox;
class TimerController;

Audio::Sound loadSound(const QString &name); // beep, ding, pop, tick (EonTimer's sounds, in resources)

struct AppSettings
{
    int beepCount = 6; // EonTimer defaults
    int beepIntervalMs = 500;
    QString sound = QStringLiteral("beep");
    bool audio = true;
    bool visual = true;
    bool precisionCalibration = false;
    int minimumLengthSeconds = 14;
    // A countdown before every timer but XY TID; the reset / clock confirm comes on its last beep. Off: start
    // the timer at the reset itself (Victor, 2026-12-07: the Gen 3 pre-timer is deprecated).
    bool preTimer = false;
    int preTimerMs = 5000; // EonTimer's Gen 3 default
    QString output; // empty = system default
    QString theme = QStringLiteral("auto");

    static AppSettings load();
    void save() const;
};

class SettingsDialog : public PokePlus::SettingsDialog
{
    Q_OBJECT
public:
    SettingsDialog(const AppSettings &settings, TimerController *controller, QWidget *parent = nullptr);
    AppSettings settings() const;

private:
    AppSettings base_;
    TimerController *controller_;
    QSpinBox *count_, *interval_, *minimumLength_, *preTimerMs_;
    QComboBox *sound_, *output_;
    QCheckBox *audio_, *visual_, *precision_, *preTimer_;
};

#endif // SETTINGSDIALOG_HPP
