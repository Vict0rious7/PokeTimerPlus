/*
 * This file is part of PokeTimerPlus
 */

#include "MainWindow.hpp"
#include "ConsoleClockBox.hpp"

#include "TimerController.hpp"
#include "TimerDisplay.hpp"
#include "TimerPanels.hpp"
#include "XYTidPanel.hpp"
#include <AppVersion.hpp>
#include <Core/Gen6/XYTid.hpp>
#include <Core/Timer/FrameRate.hpp>
#include <Core/Timer/Schedule.hpp>
#include <Core/Util/Clock.hpp>
#include <Core/Util/ClockTargets.hpp>
#include <Core/Util/StretchTaps.hpp>
#include <PokePlusUi/PokePlusUi.hpp>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTabBar>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <limits>

namespace
{
    const QString GUIDES = QStringLiteral("https://vict0rious7.github.io/pokeguideplus/");

    // The header's grey line (what the page does) and its Guide ↗ (URLs listed in the site's src/app-links.txt).
    struct PageText
    {
        QString subtitle;
        QString guide; // relative to GUIDES; empty = no link
    };

    PageText pageText(const RngType &t)
    {
        if (t.id == "e-egg")
        {
            return { QObject::tr("Held and Pickup, each with its own target and calibration."),
                     QStringLiteral("emerald/shiny-egg-breeding/") };
        }
        if (t.id == "rs-egg")
        {
            return { QObject::tr("Held and Pickup, each with its own target and calibration."), QStringLiteral("rs/shiny-egg-breeding/") };
        }
        if (t.id == "frlg-egg")
        {
            return { QObject::tr("Held and Pickup, each a seed time plus advances."), QStringLiteral("frlg/shiny-egg-breeding/") };
        }
        if (t.id == "crystal-vc-celebi")
        {
            return { QObject::tr("Phases from PokeFinderPlus; start on the VC Reset confirm."),
                     QStringLiteral("crystal-vc/shiny-celebi/") };
        }
        switch (t.timer)
        {
        case TimerTemplate::Gen3Frames:
            return { QObject::tr("Counts down from the reset to your target frame."), QStringLiteral("timers-and-calibration/#fields") };
        case TimerTemplate::SeedAdvances:
            return { QObject::tr("Seed time, then advances to your target, from PokeFinderPlus."),
                     QStringLiteral("timers-and-calibration/#fields") };
        case TimerTemplate::Gen4Delay:
            return { QObject::tr("Target delay and second, as in EonTimer."), QStringLiteral("timers-and-calibration/#fields") };
        case TimerTemplate::Gen5:
            return { QObject::tr("Delay, second or advances, by mode."), QStringLiteral("timers-and-calibration/#fields") };
        case TimerTemplate::XYTid:
            return { QObject::tr("Trainer ID and Secret ID from the opening blinks, fed by PokeFinderPlus."),
                     QStringLiteral("xyoras/xy-tid-sid/") };
        case TimerTemplate::Targets:
            return { QObject::tr("Two fossils revived on beeps give PokeFinderPlus your Gen 6 seed."),
                     QStringLiteral("xyoras/seed-finder/#full-search") };
        case TimerTemplate::Phases:
        case TimerTemplate::Custom:
            break;
        }
        return { QObject::tr("Your own phases in ms or advances, or continuous targets."), QStringLiteral("timers-and-calibration/") };
    }

    // "One. Two. Three." -> { "One.", "Two. Three." }
    std::pair<QString, QString> firstSentence(const QString &text)
    {
        const qsizetype end = text.indexOf(QLatin1String(". "));
        if (end < 0)
        {
            return { text, QString() };
        }
        return { text.left(end + 1), text.mid(end + 2) };
    }

    QString rateText(const FrameRate &f)
    {
        const QString text = QStringLiteral("%1 (%2)").arg(QString::fromStdString(f.name), QLocale::c().toString(f.fps, 'f', 4));
        return f.verified ? text : text + QObject::tr(", unverified");
    }

    QString number(double v)
    {
        return QLocale::c().toString(v, 'f', std::abs(v - std::round(v)) < 1e-9 ? 0 : 2);
    }
}

QString MainWindow::storePath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("calibrations.json"));
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), controller_(new TimerController(this))
{
    setWindowTitle(QStringLiteral("PokeTimerPlus %1").arg(QStringLiteral(POKETIMERPLUS_VERSION)));
    settings_ = AppSettings::load();
    PokePlus::applyTheme(settings_.theme); // the Poke*Plus look: Fusion, Ember palette

    std::string error;
    store_ = CalibrationFile::load(storePath().toStdString(), &error);
    if (!error.empty())
    {
        QMessageBox::warning(this, windowTitle(),
                             tr("The saved calibrations could not be read (%1). Nothing is overwritten until you save one.")
                                 .arg(QString::fromStdString(error)));
    }

    buildUi();

    // The stream opens now and stays open: the device never idles between countdowns.
    QString openError;
    if (!controller_->openOutput(settings_.output, &openError) && !openError.isEmpty())
    {
        showMessage(tr("Audio: %1").arg(openError), 10000);
    }
    applySettings();
    connect(controller_, &TimerController::outputChanged, this, &MainWindow::outputChanged);
    connect(controller_, &TimerController::outputProblem, this, [this](const QString &t) { showMessage(t, 10000); });
    connect(controller_, &TimerController::progress, this, [this](int phase, double remaining, double next, double) {
        display_->showProgress(phase - (runPreTimer_ ? 1 : 0), remaining, next); // pre-timer shows as phase -1
    });
    connect(controller_, &TimerController::continuousProgress, display_, &TimerDisplay::showContinuous);
    connect(controller_, &TimerController::beep, display_, &TimerDisplay::flash);
    connect(controller_, &TimerController::finished, this, &MainWindow::finished);
    connect(controller_, &TimerController::externalTick, this, [this](double now, double) {
        if (XYTidPanel *xy = xyPanel())
        {
            xy->tick(now);
        }
    });

    QSettings s;
    restoreGeometry(s.value("geometry").toByteArray());
    const int consoleIndex = std::clamp(s.value("console", 0).toInt(), 0, int(RngTypes::consoles().size()) - 1);
    frame_->setCurrentIndex(consoleIndex);
    showConsole(consoleIndex);
    outputChanged();
    listen();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    frame_ = new PokePlus::Frame;
    frame_->setIcon(QApplication::windowIcon());
    // Settings: the status bar button, and ⌘, (Ctrl+, elsewhere) on the window, also in the File menu (the macOS app menu).
    QAction *settingsAction = frame_->settingsAction();
    frame_->removeAction(settingsAction);
    addAction(settingsAction);
    menuBar()->addMenu(tr("&File"))->addAction(settingsAction);
    connect(frame_, &PokePlus::Frame::settingsRequested, this, &MainWindow::openSettings);
    auto *about = menuBar()->addMenu(tr("&Help"))->addAction(tr("About PokeTimerPlus"));
    about->setMenuRole(QAction::AboutRole);
    connect(about, &QAction::triggered, this, [this] {
        QMessageBox::about(this, tr("About PokeTimerPlus"),
                           tr("<b>PokeTimerPlus %1</b><br>All-in-one RNG timer.<br><br>Timer maths ported from EonTimer by DasAmpharos "
                              "(MIT). Continuous targets after FlowTimer by stringflow. Audio by miniaudio (public domain). Beep sounds "
                              "from EonTimer.<br><br>XY TID: method and timeline values by BZL, from 6genTidSearch, used with his "
                              "permission (なるほどえたきちのブログじゃねーの, "
                              "<a href=\"https://blog.bzl-web.com/entry/2020/08/31/202306\">XY</a>, "
                              "<a href=\"https://blog.bzl-web.com/entry/2020/08/24/225424\">ORAS</a>).")
                               .arg(QStringLiteral(POKETIMERPLUS_VERSION)));
    });

    // One page per console tab; the three columns move into the selected one (showConsole).
    columns_ = new QWidget;
    auto *main = new QHBoxLayout(columns_);
    main->setContentsMargins(12, 10, 12, 10);
    for (const auto &c : RngTypes::consoles())
    {
        auto *page = new QWidget;
        auto *pageLayout = new QVBoxLayout(page);
        pageLayout->setContentsMargins(0, 0, 0, 0);
        consolePages_.append(page);
        frame_->addPage(page, QString::fromStdString(c.name), QString());
    }
    consolePages_.front()->layout()->addWidget(columns_);

    // Left: played on + RNG types
    auto *left = new QVBoxLayout;
    auto *hwBox = new QGroupBox(tr("Played on"));
    auto *hwLayout = new QVBoxLayout(hwBox);
    hardware_ = new QComboBox;
    customFps_ = new QDoubleSpinBox;
    customFps_->setRange(1, 1000);
    customFps_->setDecimals(4);
    customFps_->setSuffix(tr(" fps"));
    customFps_->setKeyboardTracking(false);
    hwLayout->addWidget(hardware_);
    fixedRate_ = new QLineEdit;
    fixedRate_->setEnabled(false);
    hwLayout->addWidget(fixedRate_);
    hwLayout->addWidget(customFps_);
    left->addWidget(hwBox);
    auto *typeBox = new QGroupBox(tr("RNG"));
    auto *typeLayout = new QVBoxLayout(typeBox);
    types_ = new QListWidget;
    typeLayout->addWidget(types_);
    left->addWidget(typeBox, 1);
    auto *leftWidget = new QWidget;
    leftWidget->setLayout(left);
    left->setContentsMargins(0, 0, 0, 0);
    leftWidget->setFixedWidth(230);
    main->addWidget(leftWidget);

    // Middle: the type's fields
    // (its title is the frame's header)
    auto *middle = new QVBoxLayout;
    stack_ = new QStackedWidget;
    middle->addWidget(stack_, 1);
    note_ = PokePlus::note(QString());
    middle->addWidget(note_);
    noteDetails_ = new PokePlus::Details;
    middle->addWidget(noteDetails_);
    auto *saveRow = new QHBoxLayout;
    saveButton_ = new QPushButton(tr("Save to profile"));
    saveButton_->setToolTip(tr("Keep this calibration: it pre-fills the field next time you pick this RNG."));
    saveState_ = new QLabel;
    saveRow->addWidget(saveButton_);
    saveRow->addWidget(saveState_, 1);
    middle->addLayout(saveRow);
    main->addLayout(middle, 3);

    // Right: the timer
    auto *right = new QVBoxLayout;
    auto *timerBox = new QGroupBox(tr("Timer"));
    auto *timerLayout = new QVBoxLayout(timerBox);
    display_ = new TimerDisplay;
    timerLayout->addWidget(display_);
    right->addWidget(timerBox, 1);
    consoleClock_ = new ConsoleClockBox(ConsoleClockBox::Kind::ThreeDS);
    right->addWidget(consoleClock_);
    dsClock_ = new ConsoleClockBox(ConsoleClockBox::Kind::DS);
    right->addWidget(dsClock_);
    connect(dsClock_, &ConsoleClockBox::synced, this, &MainWindow::showNextTarget);
    nextTargetTimer_ = new QTimer(this);
    nextTargetTimer_->setInterval(200);
    connect(nextTargetTimer_, &QTimer::timeout, this, &MainWindow::showNextTarget);
    nextTargetTimer_->start();
    auto *buttons = new QHBoxLayout;
    updateButton_ = new QPushButton(tr("Update"));
    updateButton_->setToolTip(tr("Enter what you hit in the \"Hit\" fields, then Update: the calibration is corrected."));
    startButton_ = new PokePlus::PrimaryButton(tr("Start"));
    startButton_->setMinimumWidth(130);
    startButton_->setToolTip(tr("Space"));
    buttons->addWidget(updateButton_);
    buttons->addWidget(startButton_, 1);
    right->addLayout(buttons);
    main->addLayout(right, 3);

    // Status bar: messages on the left (showMessage), "Output: … · fps" at the right, then Settings….
    outputLabel_ = new QLabel;
    QFont statusFont = outputLabel_->font();
    statusFont.setPointSizeF(statusFont.pointSizeF() * 0.92);
    outputLabel_->setFont(statusFont);
    frame_->addStatusWidget(outputLabel_);
    messageTimer_ = new QTimer(this);
    messageTimer_->setSingleShot(true);
    connect(messageTimer_, &QTimer::timeout, this, [this] { frame_->setStatus(QString()); });

    connect(frame_, &PokePlus::Frame::currentChanged, this, &MainWindow::showConsole);
    connect(PokePlus::themeNotifier(), &PokePlus::ThemeNotifier::changed, this, &MainWindow::restyle);
    connect(types_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0)
        {
            selectType(types_->item(row)->data(Qt::UserRole).toString().toStdString());
        }
    });
    connect(hardware_, &QComboBox::currentIndexChanged, this, &MainWindow::hardwareChanged);
    connect(customFps_, &QDoubleSpinBox::valueChanged, this, &MainWindow::hardwareChanged);
    connect(saveButton_, &QPushButton::clicked, this, &MainWindow::saveCalibration);
    connect(updateButton_, &QPushButton::clicked, this, &MainWindow::calibrate);
    connect(startButton_, &QPushButton::clicked, this, &MainWindow::startStop);
    auto *space = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(space, &QShortcut::activated, this, &MainWindow::spacePressed);
    auto *ctrlReturn = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), this);
    connect(ctrlReturn, &QShortcut::activated, this, &MainWindow::startStop);

    setCentralWidget(frame_);
    restyle();
    resize(1080, 640);
    qApp->installEventFilter(this); // Space as a stretch tap must win over any focused field
}

void MainWindow::showConsole(int index)
{
    if (index < 0 || index >= consolePages_.size())
    {
        return;
    }
    consolePages_[index]->layout()->addWidget(columns_);
    selectConsole(index);
    consoleClock_->setVisible(console().id == "3ds");
}

void MainWindow::markStart(double timerZeroMs)
{
    timerZeroMs_ = timerZeroMs;
    if (console().id == "3ds")
    {
        consoleClock_->setStart(timerZeroMs);
    }
}

void MainWindow::showMessage(const QString &text, int ms)
{
    frame_->setStatus(text);
    messageTimer_->start(ms);
}

void MainWindow::restyle()
{
    PokePlus::setSheet(outputLabel_, QStringLiteral("color: %1;").arg(PokePlus::hex(PokePlus::Palette::current().muted)));
    updateSaveState(); // "Changed since saved." in the warn colour of the theme
}

const Console &MainWindow::console() const
{
    return RngTypes::consoles()[size_t(consoleIndex_)];
}

const RngType *MainWindow::type() const
{
    return RngTypes::find(typeId_);
}

TimerPanel *MainWindow::panel() const
{
    auto it = panels_.find(typeId_);
    return it == panels_.end() ? nullptr : it->second;
}

void MainWindow::selectConsole(int index)
{
    if (index < 0)
    {
        return;
    }
    consoleIndex_ = index;
    const Console &c = console();

    hardware_->blockSignals(true);
    hardware_->clear();
    for (const auto &id : c.frameRates)
    {
        const FrameRate *f = FrameRates::find(id);
        hardware_->addItem(rateText(*f), QString::fromStdString(id));
        hardware_->setItemData(hardware_->count() - 1, QString::fromStdString(f->source), Qt::ToolTipRole);
    }
    hardware_->addItem(tr("Custom frame rate"), QString::fromLatin1(FrameRates::Custom.data(), qsizetype(FrameRates::Custom.size())));
    auto hw = store_.hardware.find(c.id);
    int hi = hw == store_.hardware.end() ? 0 : hardware_->findData(QString::fromStdString(hw->second));
    hardware_->setCurrentIndex(std::max(0, hi));
    hardware_->blockSignals(false);
    customFps_->blockSignals(true);
    auto fps = store_.customFps.find(c.id);
    customFps_->setValue(fps == store_.customFps.end() ? 60.0 : fps->second);
    customFps_->blockSignals(false);
    customFps_->setVisible(hardware_->currentData().toString() == QLatin1String(FrameRates::Custom.data()));

    types_->blockSignals(true);
    types_->clear();
    for (const RngType *t : RngTypes::forConsole(c.id))
    {
        auto *item = new QListWidgetItem(QString::fromStdString(t->name));
        item->setData(Qt::UserRole, QString::fromStdString(t->id));
        types_->addItem(item);
    }
    types_->blockSignals(false);

    QSettings s;
    s.setValue("console", index);
    const QString last = s.value(QStringLiteral("type/%1").arg(QString::fromStdString(c.id))).toString();
    int row = 0;
    for (int i = 0; i < types_->count(); i++)
    {
        if (types_->item(i)->data(Qt::UserRole).toString() == last)
        {
            row = i;
        }
    }
    types_->setCurrentRow(row);
    selectType(types_->item(row)->data(Qt::UserRole).toString().toStdString());
}

TimerPanel *MainWindow::panelFor(const RngType &type)
{
    auto it = panels_.find(type.id);
    if (it != panels_.end())
    {
        return it->second;
    }
    TimerPanel *p = createPanel(type);
    panels_[type.id] = p;
    stack_->addWidget(p);
    prefill(type, p);
    connect(p, &TimerPanel::changed, this, [this] {
        updatePreview();
        updateSaveState();
    });
    connect(p, &TimerPanel::calibrationEdited, this, &MainWindow::updateSaveState);
    connect(p, &TimerPanel::sectionChanged, this, [this] {
        updateNote();
        updateSaveState();
    });
    connect(p, &TimerPanel::setTargetRequested, this, &MainWindow::setTarget);
    if (auto *xy = qobject_cast<XYTidPanel *>(p))
    {
        xy->setCountdown(settings_.beepCount, settings_.beepIntervalMs);
        connect(xy, &XYTidPanel::beepsChanged, controller_, &TimerController::setExternalBeeps);
        connect(xy, &XYTidPanel::message, this, [this](const QString &text) { showMessage(text, 10000); });
        connect(xy, &XYTidPanel::countdown, this, [this](double remaining, const QString &label) {
            display_->showLabelled(label, remaining, std::numeric_limits<double>::quiet_NaN());
        });
    }
    if (auto *custom = qobject_cast<CustomPanel *>(p))
    {
        connect(custom, &TimerPanel::addTargetRequested, this, [this, custom](double value, bool frames) {
            if (!controller_->isContinuous())
            {
                return;
            }
            if (!controller_->addTarget(custom->resolveTarget(calibrator(), value, frames)))
            {
                showMessage(tr("That target has already passed."), 4000);
            }
            custom->showTargets(controller_->targets(), calibrator());
        });
        connect(custom, &TimerPanel::nudgeRequested, this, [this, custom](int frames) {
            controller_->nudgeLastTarget(frames * calibrator().msPerFrame());
            custom->showTargets(controller_->targets(), calibrator());
        });
        connect(custom, &TimerPanel::clearTapsRequested, this, [this] {
            taps_.clear();
            showTaps();
        });
        connect(custom, &TimerPanel::removeLastRequested, this, [this, custom] {
            controller_->removeLastTarget();
            custom->showTargets(controller_->targets(), calibrator());
        });
    }
    return p;
}

void MainWindow::prefill(const RngType &type, TimerPanel *panel)
{
    for (int i = 0; i < panel->sectionCount(); i++)
    {
        const std::string key = RngTypes::calibrationKey(type, type.sections[size_t(i)]);
        auto it = store_.calibrations.find(key);
        panel->section(i)->setCalibration(it == store_.calibrations.end() ? Fields() : it->second);
        if (auto *custom = qobject_cast<CustomPanel *>(panel->section(i)))
        {
            auto phases = store_.customPhases.find(key);
            if (phases != store_.customPhases.end())
            {
                custom->setLayout(phases->second);
            }
            else
            {
                custom->setLayout({ { CustomUnit::Milliseconds, 5000, 0 }, { CustomUnit::Advances, 0, 0 } });
            }
            std::vector<CustomPhase> defaults; // the section's own targets (Full Search)
            for (const RngTarget &t : type.sections[size_t(i)].targets)
            {
                defaults.push_back({ CustomUnit::Advances, t.frame, 0 });
            }
            auto targets = store_.continuousTargets.find(key);
            custom->setPlannedTargets(targets != store_.continuousTargets.end() ? targets->second : defaults);
        }
    }
}

void MainWindow::selectType(const std::string &id)
{
    const RngType *t = RngTypes::find(id);
    if (!t || controller_->isRunning())
    {
        return;
    }
    typeId_ = id;
    QSettings().setValue(QStringLiteral("type/%1").arg(QString::fromStdString(t->console)), QString::fromStdString(id));
    stack_->setCurrentWidget(panelFor(*t));
    // A type with its own frame rate (Crystal VC Celebi) shows it greyed; the tab's choice stays as it is
    const FrameRate *fixed = FrameRates::find(t->frameRate);
    if (fixed)
    {
        fixedRate_->setText(rateText(*fixed));
        fixedRate_->setCursorPosition(0);
        fixedRate_->setToolTip(QString::fromStdString(fixed->source));
    }
    fixedRate_->setVisible(fixed);
    hardware_->setVisible(!fixed);
    customFps_->setVisible(!fixed && hardware_->currentData().toString() == QLatin1String(FrameRates::Custom.data()));
    const PageText text = pageText(*t);
    frame_->setPageHeader(consoleIndex_, QString::fromStdString(t->name), text.subtitle);
    frame_->setPageGuide(consoleIndex_, text.guide.isEmpty() ? QString() : GUIDES + text.guide);
    dsClock_->setVisible(t->timer == TimerTemplate::Gen5);
    updateNote();
    updateSaveState();
    updatePreview();
    outputChanged(); // the status bar's fps
}

void MainWindow::hardwareChanged()
{
    const QString id = hardware_->currentData().toString();
    customFps_->setVisible(id == QLatin1String(FrameRates::Custom.data()));
    store_.hardware[console().id] = id.toStdString();
    store_.customFps[console().id] = customFps_->value();
    saveStore();
    updatePreview();
    outputLabel_->setToolTip(QString());
    outputChanged();
}

Calibrator MainWindow::calibrator() const
{
    const RngType *t = type();
    const std::string id = t && !t->frameRate.empty() ? t->frameRate : hardware_->currentData().toString().toStdString();
    return Calibrator(FrameRates::fps(id, customFps_->value()), settings_.precisionCalibration, settings_.minimumLengthSeconds);
}

double MainWindow::preTimerMs() const
{
    return settings_.preTimer ? settings_.preTimerMs : 0;
}

std::string MainWindow::currentKey() const
{
    const RngType *t = type();
    TimerPanel *p = panel();
    if (!t || !p)
    {
        return { };
    }
    return RngTypes::calibrationKey(*t, t->sections[size_t(p->currentSection())]);
}

void MainWindow::updateNote()
{
    const RngType *t = type();
    TimerPanel *p = panel();
    const std::string note = t && p ? t->sections[size_t(p->currentSection())].note : std::string();
    // One help line: a one-sentence note as is, a longer one as its first sentence with the rest behind Details.
    const auto [first, rest] = firstSentence(QString::fromStdString(note));
    note_->setText(first);
    note_->setVisible(!note.empty() && rest.isEmpty());
    noteDetails_->setVisible(!rest.isEmpty());
    if (!rest.isEmpty())
    {
        noteDetails_->setStatus(first);
        QLayoutItem *old;
        while ((old = noteDetails_->body()->takeAt(0)))
        {
            delete old->widget();
            delete old;
        }
        noteDetails_->body()->addWidget(PokePlus::note(rest));
    }
}

void MainWindow::updateSaveState()
{
    TimerPanel *p = panel();
    if (!p)
    {
        return;
    }
    const std::string key = currentKey();
    TimerPanel *section = p->current();
    auto it = store_.calibrations.find(key);
    bool same = it != store_.calibrations.end() && it->second == section->calibration();
    if (auto *custom = qobject_cast<CustomPanel *>(section))
    {
        auto samePhases = [](const std::vector<CustomPhase> *saved, const std::vector<CustomPhase> &mine) {
            bool equal = saved && saved->size() == mine.size();
            for (size_t i = 0; equal && i < mine.size(); i++)
            {
                equal = (*saved)[i].unit == mine[i].unit && (*saved)[i].target == mine[i].target
                    && (*saved)[i].calibration == mine[i].calibration;
            }
            return equal;
        };
        auto phases = store_.customPhases.find(key);
        auto targets = store_.continuousTargets.find(key);
        const std::vector<CustomPhase> noTargets;
        same = same && samePhases(phases != store_.customPhases.end() ? &phases->second : nullptr, custom->layout())
            && samePhases(targets != store_.continuousTargets.end() ? &targets->second : &noTargets, custom->plannedTargets());
    }
    if (it == store_.calibrations.end())
    {
        saveState_->setText(tr("No calibration saved for this RNG yet (defaults shown)."));
    }
    else if (same)
    {
        saveState_->setText(tr("Saved calibration."));
    }
    else
    {
        saveState_->setText(tr("<span style='color:%1'>Changed since saved.</span>").arg(PokePlus::warnColor().name()));
    }
}

void MainWindow::saveCalibration()
{
    TimerPanel *p = panel();
    if (!p)
    {
        return;
    }
    const std::string key = currentKey();
    store_.set(key, p->current()->calibration());
    if (auto *custom = qobject_cast<CustomPanel *>(p->current()))
    {
        store_.customPhases[key] = custom->layout();
        store_.continuousTargets[key] = custom->plannedTargets();
    }
    saveStore();
    updateSaveState();
    QStringList parts;
    for (const auto &[name, value] : store_.calibrations[key])
    {
        if (name != "isContinuous")
        {
            parts << QStringLiteral("%1 %2").arg(QString::fromStdString(name), number(value));
        }
    }
    showMessage(tr("Saved: %1").arg(parts.join(QStringLiteral(", "))), 5000);
}

void MainWindow::saveStore()
{
    std::string error;
    if (!CalibrationFile::save(storePath().toStdString(), store_, &error))
    {
        showMessage(tr("Could not save: %1").arg(QString::fromStdString(error)), 10000);
    }
}

void MainWindow::updatePreview()
{
    TimerPanel *p = panel();
    if (!p || controller_->isRunning())
    {
        return;
    }
    const Calibrator cal = calibrator();
    if (p->current()->isContinuous())
    {
        if (auto *custom = qobject_cast<CustomPanel *>(p->current()))
        {
            custom->showPlan(cal);
        }
        display_->showPhases(preTimerMs(), std::numeric_limits<double>::quiet_NaN());
        display_->setMinutesBefore(-1);
        return;
    }
    const auto phases = withPreTimer(p->current()->phases(cal), preTimerMs());
    display_->showPhases(phases.empty() ? 0 : phases[0], phases.size() > 1 ? phases[1] : std::numeric_limits<double>::quiet_NaN());
    display_->setMinutesBefore(p->current()->minutesBefore(cal));
    showNextTarget();
}

Gen5Panel *MainWindow::gen5Panel() const
{
    TimerPanel *p = panel();
    return p ? qobject_cast<Gen5Panel *>(p->current()) : nullptr;
}

void MainWindow::showNextTarget()
{
    if (Gen5Panel *gen5 = gen5Panel(); gen5 && gen5->hasTargets())
    {
        gen5->showNext(calibrator(), dsClock_->time(Clock::nowMs()));
    }
}

XYTidPanel *MainWindow::xyPanel() const
{
    TimerPanel *p = panel();
    return p ? qobject_cast<XYTidPanel *>(p->current()) : nullptr;
}

bool MainWindow::stretchTapsActive() const
{
    return controller_->isContinuous() && console().id == "3ds";
}

void MainWindow::showTaps()
{
    if (auto *custom = panel() ? qobject_cast<CustomPanel *>(panel()->current()) : nullptr)
    {
        custom->showTaps(int(taps_.size()), taps_.empty() ? 0 : taps_.back() / calibrator().msPerFrame());
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress && stretchTapsActive())
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Space && key->modifiers() == Qt::NoModifier)
        {
            const double ms = Clock::nowMs() - timerZeroMs_;
            if (!key->isAutoRepeat() && ms >= 0)
            {
                taps_.push_back(ms);
                showTaps();
            }
            return true; // never a stop: the run goes on (Stop: the button or Ctrl+Return)
        }
    }
    if (event->type() == QEvent::ShortcutOverride && stretchTapsActive())
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Space && key->modifiers() == Qt::NoModifier)
        {
            event->accept();
            return true; // no shortcut: the key press itself comes next, and is taken above
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::spacePressed()
{
    XYTidPanel *xy = xyPanel();
    if (xy && xy->isSessionRunning())
    {
        xy->stepPressed(Clock::nowMs());
        return;
    }
    startStop();
}

void MainWindow::setRunningUi(bool running)
{
    startButton_->setText(running ? tr("Stop") : tr("Start"));
    frame_->tabBar()->setEnabled(!running);
    types_->setEnabled(!running);
    hardware_->setEnabled(!running);
    customFps_->setEnabled(!running);
    updateButton_->setEnabled(!running);
    if (TimerPanel *p = panel())
    {
        p->setRunning(running);
        if (auto *custom = qobject_cast<CustomPanel *>(p->current()); custom && !running)
        {
            custom->showPlan(calibrator());
        }
    }
}

void MainWindow::startStop()
{
    TimerPanel *p = panel();
    if (!p)
    {
        return;
    }
    if (controller_->isRunning())
    {
        controller_->stop();
        if (XYTidPanel *xy = xyPanel())
        {
            xy->stopSession();
        }
        finished();
        return;
    }
    if (XYTidPanel *xy = xyPanel())
    {
        if (!xy->hasHandoff())
        {
            showMessage(tr("Fill in the state and the first tap."), 6000);
            return;
        }
        controller_->startExternal();
        xy->startSession(Clock::nowMs());
        markStart(Clock::nowMs());
        setRunningUi(true);
        // Space must reach the step, not a text field that had the focus
        if (QWidget *focus = QApplication::focusWidget())
        {
            focus->clearFocus();
        }
        return;
    }
    if (p->current()->isContinuous())
    {
        runPreTimer_ = preTimerMs() > 0;
        taps_.clear();
        controller_->startContinuous(preTimerMs());
        markStart(Clock::nowMs() + preTimerMs());
        // The targets set before Start (counted from the reset, like the ones added while it runs)
        auto *custom = qobject_cast<CustomPanel *>(p->current());
        if (custom)
        {
            for (const CustomPhase &t : custom->plannedTargets())
            {
                controller_->addTarget(custom->resolveTarget(calibrator(), t.target, t.unit != CustomUnit::Milliseconds));
            }
        }
        setRunningUi(true);
        if (custom)
        {
            custom->showTargets(controller_->targets(), calibrator());
            custom->showTaps(0, 0);
        }
        return;
    }
    if (Gen5Panel *gen5 = gen5Panel(); gen5 && gen5->hasTargets())
    {
        // The beeps are placed on the DS clock, whenever Start is pressed: no pre-timer
        const auto now = dsClock_->time(Clock::nowMs());
        if (!now)
        {
            showMessage(tr("Set the DS clock first."), 6000);
            return;
        }
        const auto aimed = gen5->aim(calibrator(), *now);
        if (aimed.empty())
        {
            showMessage(tr("No target left in the list."), 6000);
            return;
        }
        runPreTimer_ = false;
        controller_->start(aimed);
        markStart(Clock::nowMs());
        setRunningUi(true);
        return;
    }
    const auto phases = p->current()->phases(calibrator());
    if (phases.empty())
    {
        showMessage(tr("Enter the targets first."), 4000);
        return;
    }
    runPreTimer_ = preTimerMs() > 0;
    controller_->start(withPreTimer(phases, preTimerMs()));
    markStart(Clock::nowMs() + preTimerMs());
    setRunningUi(true);
}

void MainWindow::finished()
{
    setRunningUi(false);
    if (controller_->slipCount() > 0)
    {
        showMessage(tr("The audio output stalled %n time(s); the beeps were put back on time.", nullptr, controller_->slipCount()), 8000);
    }
    QTimer::singleShot(800, this, &MainWindow::updatePreview);
}

void MainWindow::calibrate()
{
    TimerPanel *p = panel();
    if (p && p->current()->calibrate(calibrator()))
    {
        showMessage(tr("Calibration updated. \"Save to profile\" keeps it for next time."), 5000);
    }
    else
    {
        showMessage(tr("Enter what you hit first."), 4000);
    }
}

void MainWindow::setTarget()
{
    TimerPanel *p = panel();
    auto *gen3 = p ? qobject_cast<Gen3FramesPanel *>(p->current()) : nullptr;
    if (!gen3 || !controller_->isRunning())
    {
        return;
    }
    if (!controller_->setPhase(runPreTimer_ ? 1 : 0, gen3->targetPhase(calibrator())))
    {
        showMessage(tr("That target has already passed."), 5000);
    }
}

void MainWindow::applySettings()
{
    controller_->setSound(loadSound(settings_.sound));
    controller_->setBeeps(settings_.beepCount, settings_.beepIntervalMs);
    for (const auto &[id, p] : panels_)
    {
        if (auto *xy = qobject_cast<XYTidPanel *>(p))
        {
            xy->setCountdown(settings_.beepCount, settings_.beepIntervalMs);
        }
    }
    controller_->setAudio(settings_.audio);
    controller_->setVisual(settings_.visual);
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(settings_, controller_, this);
    if (dialog.exec() == QDialog::Accepted)
    {
        const AppSettings next = dialog.settings();
        const bool outputChangedByUser = next.output != settings_.output;
        settings_ = next;
        settings_.save();
        PokePlus::applyTheme(settings_.theme);
        if (outputChangedByUser)
        {
            QString error;
            if (!controller_->openOutput(settings_.output, &error) && !error.isEmpty())
            {
                showMessage(tr("Audio: %1").arg(error), 10000);
            }
            outputChanged();
        }
    }
    applySettings(); // also restores the beeps after a Test
    updatePreview();
}

void MainWindow::outputChanged()
{
    const QString name = controller_->outputName();
    outputLabel_->setText(tr("Output: %1  ·  %2 fps")
                              .arg(name.isEmpty() ? tr("none") : name,
                                   QLocale::c().toString(calibrator().msPerFrame() > 0 ? 1000.0 / calibrator().msPerFrame() : 0, 'f', 4)));
    outputLabel_->setToolTip(controller_->outputDetails());
}

void MainWindow::listen()
{
    // Development aid: POKETIMERPLUS_SOCKET=<name>, another socket than the app in use
    const QString name = qEnvironmentVariable("POKETIMERPLUS_SOCKET", QString::fromLatin1(XYTid::SOCKET_NAME));
    if (qEnvironmentVariableIsSet("POKETIMERPLUS_SANDBOX") && !qEnvironmentVariableIsSet("POKETIMERPLUS_SOCKET"))
    {
        return; // a test build never takes the socket from the app in use
    }
    server_ = new QLocalServer(this);
    server_->setSocketOptions(QLocalServer::UserAccessOption);
    if (!server_->listen(name))
    {
        // A crashed instance can leave the socket file behind (Unix); a running one keeps it
        QLocalSocket probe;
        probe.connectToServer(name);
        if (!probe.waitForConnected(300))
        {
            QLocalServer::removeServer(name);
            server_->listen(name);
        }
    }
#ifdef Q_OS_UNIX
    // Another copy open at the same time (an older build) deletes the socket file when it quits, even once this one has
    // taken it over: this one would go on listening where nobody finds it. Then it puts its own back.
    auto *check = new QTimer(this);
    check->setInterval(2000);
    connect(check, &QTimer::timeout, this, [this, name] {
        if (!server_->isListening() || !QFile::exists(server_->fullServerName()))
        {
            QLocalSocket probe;
            probe.connectToServer(name);
            if (!probe.waitForConnected(100)) // a copy that answers keeps it
            {
                server_->close();
                server_->listen(name);
            }
        }
    });
    check->start();
#endif
    connect(server_, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *socket = server_->nextPendingConnection())
        {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                while (socket->canReadLine())
                {
                    socket->write(receiveHandoff(socket->readLine().trimmed()) + "\n");
                    socket->flush();
                }
            });
        }
    });
}

QByteArray MainWindow::receiveHandoff(const QByteArray &line)
{
    if (line.startsWith("celebi "))
    {
        return receiveCelebi(line);
    }
    if (line.startsWith("clock-targets "))
    {
        return receiveClockTargets(line);
    }
    // PokeFinderPlus Field TinyMT (Core/Util/StretchTaps.hpp): the stretch taps, and the plan's targets
    if (line == "taps")
    {
        std::vector<double> frames;
        for (double ms : taps_)
        {
            frames.push_back(ms / calibrator().msPerFrame());
        }
        auto *clock = consoleClock_->isVisible() ? consoleClock_ : nullptr;
        const double now = controller_->isRunning() ? (Clock::nowMs() - timerZeroMs_) / calibrator().msPerFrame() : 0;
        return QByteArray::fromStdString(StretchTaps::tapsLine(clock ? clock->startText().toStdString() : std::string(), now, frames));
    }
    if (line.startsWith("targets "))
    {
        auto frames = StretchTaps::parseTargets(line.toStdString());
        auto *custom = panel() ? qobject_cast<CustomPanel *>(panel()->current()) : nullptr;
        if (!frames)
        {
            return "ERROR";
        }
        if (!custom || !controller_->isContinuous())
        {
            return "BUSY";
        }
        for (double f : *frames)
        {
            controller_->addTarget(custom->resolveTarget(calibrator(), f, true));
        }
        custom->showTargets(controller_->targets(), calibrator());
        return "OK";
    }
    auto handoff = XYTid::Handoff::fromString(line.toStdString());
    if (!handoff)
    {
        return "ERROR";
    }
    if (controller_->isRunning())
    {
        return "BUSY";
    }
    const auto &list = RngTypes::consoles();
    for (int i = 0; i < int(list.size()); i++)
    {
        if (list[size_t(i)].id == "3ds")
        {
            frame_->setCurrentIndex(i); // selects the console's last type
        }
    }
    for (int row = 0; row < types_->count(); row++)
    {
        if (types_->item(row)->data(Qt::UserRole).toString() == QLatin1String("xy-tid"))
        {
            types_->setCurrentRow(row);
        }
    }
    XYTidPanel *xy = xyPanel();
    if (!xy || !xy->load(*handoff))
    {
        return "ERROR";
    }
    startStop(); // the blink beeps start at once: you are on the professor's screen
    raise();
    activateWindow();
    return "OK";
}

// PokeFinderPlus Gen 2 Celebi: "celebi plan=<name> lang=<xx> calibration=<ms> phases=<f1>,<f2>,...[ show=1]" with phases in GB
// frames. They become Custom phases in advances (the type's fixed frame rate, gbc-vc: 59.8312 fps), the calibration (ms) on the
// first one. The timer is not started: the player starts it on the VC Reset confirm. The window comes to the front only with
// show=1 (the player pressed Send); automatic updates stay in the background.
QByteArray MainWindow::receiveCelebi(const QByteArray &line)
{
    std::vector<int> frames;
    bool show = false;
    int calibration = 0;
    bool calOk = false;
    QByteArray plan;
    for (const QByteArray &part : line.split(' '))
    {
        int eq = part.indexOf('=');
        if (eq < 0)
        {
            continue;
        }
        const QByteArray k = part.left(eq), v = part.mid(eq + 1);
        if (k == "phases")
        {
            for (const QByteArray &f : v.split(','))
            {
                bool ok = false;
                int n = f.toInt(&ok);
                if (!ok || n <= 0 || n > 100000)
                {
                    return "ERROR";
                }
                frames.push_back(n);
            }
        }
        else if (k == "calibration")
        {
            calibration = v.toInt(&calOk);
        }
        else if (k == "show")
        {
            show = v == "1";
        }
        else if (k == "plan")
        {
            plan = v;
        }
    }
    if (frames.empty() || frames.size() > 12 || !calOk)
    {
        return "ERROR";
    }
    if (controller_->isRunning())
    {
        return "BUSY";
    }
    const auto &list = RngTypes::consoles();
    for (int i = 0; i < int(list.size()); i++)
    {
        if (list[size_t(i)].id == "3ds")
        {
            frame_->setCurrentIndex(i);
        }
    }
    for (int row = 0; row < types_->count(); row++)
    {
        if (types_->item(row)->data(Qt::UserRole).toString() == QLatin1String("crystal-vc-celebi"))
        {
            types_->setCurrentRow(row);
        }
    }
    TimerPanel *p = panel();
    auto *custom = p ? qobject_cast<CustomPanel *>(p->current()) : nullptr;
    if (!custom || typeId_ != "crystal-vc-celebi")
    {
        return "ERROR";
    }
    std::vector<CustomPhase> phases;
    for (size_t i = 0; i < frames.size(); i++)
    {
        phases.push_back({ CustomUnit::Advances, frames[i], i == 0 ? double(calibration) : 0.0 });
    }
    custom->setLayout(phases);
    updatePreview();
    updateSaveState();
    showMessage(tr("Crystal VC Celebi: %1 phases from PokeFinderPlus (%2). Start on the VC Reset confirm.")
                    .arg(frames.size())
                    .arg(QString::fromLatin1(plan)),
                15000);
    if (show)
    {
        raise();
        activateWindow();
    }
    return "OK";
}

// PokeFinderPlus Gen 5 Wild / Static: targets with a date and time (Core/Util/ClockTargets.hpp). They replace the list of the
// BW / B2W2 page, also while it aims at a target of the old one. Nothing starts: Space aims at the next target.
QByteArray MainWindow::receiveClockTargets(const QByteArray &line)
{
    auto targets = ClockTargets::parse(std::string_view(line.constData(), size_t(line.size())));
    if (!targets)
    {
        return "ERROR";
    }
    if (controller_->isRunning())
    {
        Gen5Panel *gen5 = gen5Panel();
        if (!gen5 || !gen5->hasTargets())
        {
            return "BUSY";
        }
        gen5->setTargets(std::move(*targets));
        return "OK";
    }
    selectPage("ds", "bw");
    Gen5Panel *gen5 = gen5Panel();
    if (!gen5)
    {
        return "ERROR";
    }
    const int count = int(targets->size());
    gen5->setTargets(std::move(*targets));
    showMessage(tr("%n target(s) from PokeFinderPlus.", nullptr, count), 6000);
    // Space must start the timer, not press a field that had the focus
    if (QWidget *focus = focusWidget())
    {
        focus->clearFocus();
    }
    raise();
    activateWindow();
    return "OK";
}

void MainWindow::selectPage(const char *consoleId, const char *typeId)
{
    const auto &list = RngTypes::consoles();
    for (int i = 0; i < int(list.size()); i++)
    {
        if (list[size_t(i)].id == consoleId)
        {
            frame_->setCurrentIndex(i);
        }
    }
    for (int row = 0; row < types_->count(); row++)
    {
        if (types_->item(row)->data(Qt::UserRole).toString() == QLatin1String(typeId))
        {
            types_->setCurrentRow(row);
        }
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    controller_->stop();
    QSettings s;
    s.setValue("geometry", saveGeometry());
    event->accept();
}
