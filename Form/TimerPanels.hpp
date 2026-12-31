/*
 * This file is part of PokeTimerPlus
 * One panel per timer template. A panel shows the targets (empty or last used), the calibration
 * (pre-filled from what was saved for that RNG type) and "hit" fields for Update.
 */

#ifndef TIMERPANELS_HPP
#define TIMERPANELS_HPP

#include <Core/Timer/Calibrator.hpp>
#include <Core/Timer/RngTypes.hpp>
#include <Core/Timer/Timers.hpp>
#include <Core/Util/ClockTargets.hpp>
#include <QWidget>
#include <map>
#include <optional>
#include <string>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTabBar;
class QTableWidget;

using Fields = std::map<std::string, double>;

class TimerPanel : public QWidget
{
    Q_OBJECT
public:
    using QWidget::QWidget;

    // Sections (egg types have Held / Pickup); a plain panel is its own single section.
    virtual int sectionCount() const
    {
        return 1;
    }
    virtual TimerPanel *section(int)
    {
        return this;
    }
    virtual TimerPanel *current()
    {
        return this;
    }
    virtual int currentSection() const
    {
        return 0;
    }

    virtual Fields calibration() const = 0;
    virtual void setCalibration(const Fields &fields) = 0; // missing fields take the defaults
    virtual std::vector<double> phases(const Calibrator &calibrator) const = 0;
    virtual bool calibrate(const Calibrator &calibrator) = 0; // from the hit fields, then clears them
    virtual int minutesBefore(const Calibrator &) const
    {
        return -1;
    }
    virtual bool isContinuous() const
    {
        return false;
    }
    virtual void setRunning(bool)
    {
    }

signals:
    void changed(); // anything that changes the preview
    void calibrationEdited();
    void sectionChanged();
    void setTargetRequested(); // Gen 3 Variable Target, while running
    void addTargetRequested(double value, bool frames); // continuous custom timer
    void nudgeRequested(int frames);
    void removeLastRequested();
    void clearTapsRequested(); // continuous custom timer: forget the stretch taps

protected:
    static QSpinBox *spin(int min, int max, const QString &suffix = { });
    static QSpinBox *targetSpin(int max, const QString &suffix = { }); // shows empty at 0
    static QDoubleSpinBox *doubleSpin(const QString &suffix = { });
    static QLineEdit *hitEdit(const QString &placeholder);
    static std::optional<double> hit(const QLineEdit *edit);
    static double field(const Fields &f, const char *key, double fallback);
    void watch(QSpinBox *s, bool isCalibration);
    void watch(QDoubleSpinBox *s, bool isCalibration);
    bool loading_ = false;
};

// EonTimer Gen 3: target frame, calibration in ms (the pre-timer is the Settings one, added at Start). Fields: ms
class Gen3FramesPanel : public TimerPanel
{
    Q_OBJECT
public:
    explicit Gen3FramesPanel(QWidget *parent = nullptr);
    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;
    void setRunning(bool running) override;
    double targetPhase(const Calibrator &calibrator) const;

private:
    void updateRows();
    QSpinBox *targetFrame_;
    QCheckBox *variable_;
    QPushButton *setTarget_;
    QDoubleSpinBox *calibration_;
    QLineEdit *frameHit_;
    bool running_ = false;
};

// FRLG: initial seed time (ms) + advances, each with a calibration. Fields: seedMs, advances
class SeedAdvancesPanel : public TimerPanel
{
    Q_OBJECT
public:
    explicit SeedAdvancesPanel(QWidget *parent = nullptr);
    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;

private:
    QSpinBox *seed_, *advances_, *advancesCalibration_;
    QDoubleSpinBox *seedCalibration_;
    QLineEdit *seedHit_, *advanceHit_;
};

// EonTimer Gen 4. Fields: delay, second
class Gen4DelayPanel : public TimerPanel
{
    Q_OBJECT
public:
    explicit Gen4DelayPanel(QWidget *parent = nullptr);
    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;
    int minutesBefore(const Calibrator &calibrator) const override;

private:
    Gen4Targets targets() const;
    QSpinBox *targetDelay_, *targetSecond_, *calibratedDelay_, *calibratedSecond_;
    QLineEdit *delayHit_;
};

// EonTimer Gen 5. Fields: calibration, entralink, frame.
// PokeTimerPlus: a list of targets sent by PokeFinderPlus takes the place of Target second (Standard mode). Start then aims at
// the next one that can be reached on the DS clock.
class Gen5Panel : public TimerPanel
{
    Q_OBJECT
public:
    explicit Gen5Panel(QWidget *parent = nullptr);
    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;
    int minutesBefore(const Calibrator &calibrator) const override;
    void setRunning(bool running) override;

    void setTargets(std::vector<ClockTargets::Target> targets); // a new list, in Standard mode; an empty one clears it
    bool hasTargets() const; // a list is loaded and used
    // The next target on a clock at now (ClockTargets time); nullopt = the clock isn't set
    void showNext(const Calibrator &calibrator, std::optional<double> now);
    // Aims at the next target: its phase from now, empty if none is left
    std::vector<double> aim(const Calibrator &calibrator, double now);

private:
    Gen5Targets targets() const;
    Gen5Calibration cal() const;
    void updateRows();
    size_t nextTarget(const Calibrator &calibrator, double now) const;
    void showTarget(const ClockTargets::Target *target);
    QFormLayout *form_;
    QComboBox *mode_;
    QSpinBox *targetDelay_, *targetSecond_, *targetAdvances_, *calibration_, *entralink_;
    QDoubleSpinBox *frame_;
    QLineEdit *delayHit_, *secondHit_, *advancesHit_;
    // The list from PokeFinderPlus
    ClockTargets::Queue queue_;
    std::optional<ClockTargets::Target> aimed_; // the last target aimed at: what Second hit is compared with
    size_t shown_ = 0; // the target Skip passes over
    bool running_ = false;
    QGroupBox *list_;
    QLabel *listState_, *listTime_, *listButtons_, *listDetails_, *listThen_, *listAimed_;
    QPushButton *skip_, *clear_;
};

// Free phases, or continuous (the clock runs; targets set before Start, more added on the fly). Fields: continuous (ms)
class CustomPanel : public TimerPanel
{
    Q_OBJECT
public:
    enum class Mode
    {
        Free, // the Continuous box chooses
        Phases, // never continuous: no box
        Targets // always continuous: no box
    };

    explicit CustomPanel(Mode mode = Mode::Free, QWidget *parent = nullptr);
    // Mode::Targets: what each target is for, first to last. The targets are kept in time order.
    void setTargetNames(const QStringList &names);
    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;
    bool isContinuous() const override;
    void setRunning(bool running) override;

    std::vector<CustomPhase> layout() const;
    void setLayout(const std::vector<CustomPhase> &phases);
    // Continuous mode. The plan = targets set while stopped (Advances = frames, Milliseconds = ms): kept from one
    // start to the next and saved with the profile. Targets added while it runs are for that run only.
    std::vector<CustomPhase> plannedTargets() const;
    void setPlannedTargets(const std::vector<CustomPhase> &targets);
    double resolveTarget(const Calibrator &calibrator, double value, bool frames) const; // ms from start
    void showTargets(const std::vector<double> &targetsMs, const Calibrator &calibrator); // while running
    void showPlan(const Calibrator &calibrator); // while stopped
    void showTaps(int count, double lastFrame); // stretch taps of this run (Space)

private:
    void addRow(const CustomPhase &phase);
    void updateMode();
    static QString typedText(double value, bool frames);
    QString targetText(size_t index, size_t count, double value, bool frames, double ms) const; // a line of the list
    Mode mode_;
    QStringList targetNames_;
    QCheckBox *continuous_;
    double savedContinuous_ = 0; // isContinuous as read, given back as is when the mode is fixed
    QStackedWidget *stack_;
    QTableWidget *table_;
    // continuous
    QSpinBox *target_;
    QComboBox *unit_;
    QDoubleSpinBox *continuousCalibration_;
    QPushButton *add_;
    QListWidget *targets_;
    QPushButton *minus_, *plus_, *removeLast_;
    QLabel *taps_;
    QPushButton *clearTaps_;
    QLineEdit *continuousHit_;
    std::vector<CustomPhase> plan_;
    std::vector<std::pair<double, bool>> typed_; // targets of the current / last run as typed, for Update
    bool running_ = false;
};

// Two sections (Held / Pickup) of the same template, each with its own calibration.
class SectionedPanel : public TimerPanel
{
    Q_OBJECT
public:
    SectionedPanel(const std::vector<RngSection> &sections, TimerTemplate timer, QWidget *parent = nullptr);
    int sectionCount() const override;
    TimerPanel *section(int index) override;
    TimerPanel *current() override;
    int currentSection() const override;

    Fields calibration() const override;
    void setCalibration(const Fields &fields) override;
    std::vector<double> phases(const Calibrator &calibrator) const override;
    bool calibrate(const Calibrator &calibrator) override;
    void setRunning(bool running) override;

private:
    QTabBar *bar_;
    QStackedWidget *stack_;
    std::vector<TimerPanel *> panels_;
};

TimerPanel *createPanel(const RngType &type);

#endif // TIMERPANELS_HPP
