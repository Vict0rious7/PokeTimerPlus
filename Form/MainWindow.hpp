/*
 * This file is part of PokeTimerPlus
 * Console tabs (GB/GBA | DS | 3DS | Switch) -> RNG types -> that type's fields, with its saved
 * calibration pre-filled; the timer on the right.
 */

#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include "SettingsDialog.hpp"
#include <Core/Profile/CalibrationStore.hpp>
#include <Core/Timer/Calibrator.hpp>
#include <Core/Timer/RngTypes.hpp>
#include <QMainWindow>
#include <map>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QLocalServer;
class QLocalSocket;
class QPushButton;
class QStackedWidget;
class QTimer;
namespace PokePlus
{
    class Details;
    class Frame;
}
class ConsoleClockBox;
class Gen5Panel;
class TimerController;
class TimerDisplay;
class TimerPanel;
class XYTidPanel;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    static QString storePath();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void showConsole(int index); // the frame's tab: moves the shared columns into its page
    void selectConsole(int index);
    void selectType(const std::string &id);
    void hardwareChanged();
    TimerPanel *panelFor(const RngType &type);
    void prefill(const RngType &type, TimerPanel *panel);
    Calibrator calibrator() const;
    double preTimerMs() const; // Settings pre-timer, 0 when off
    std::string currentKey() const;
    void saveCalibration();
    void updateSaveState();
    void updateNote();
    void updatePreview();
    void startStop();
    void spacePressed(); // Start/Stop, or the next step of a running XY TID
    void setRunningUi(bool running);
    void markStart(double timerZeroMs); // the 3DS / PokeGear clock notes the time of the timer's zero (the reset)
    XYTidPanel *xyPanel() const; // the current panel if it is XY TID
    Gen5Panel *gen5Panel() const; // the current panel if it is the Gen 5 one
    void showNextTarget(); // Gen 5: the next target of PokeFinderPlus' list on the DS clock
    void listen(); // PokeFinderPlus' "Send to PokeTimerPlus"
    QByteArray receiveHandoff(const QByteArray &line);
    QByteArray receiveCelebi(const QByteArray &line); // PokeFinderPlus Gen 2 Celebi phases
    QByteArray receiveClockTargets(const QByteArray &line); // PokeFinderPlus Gen 5 targets, for the DS clock
    void selectPage(const char *consoleId, const char *typeId);
    void calibrate();
    void setTarget();
    void finished();
    void applySettings();
    void openSettings();
    void outputChanged();
    void saveStore();
    void showMessage(const QString &text, int ms); // in the frame's status bar, then gone
    void restyle(); // after a theme change

    const Console &console() const;
    const RngType *type() const;
    TimerPanel *panel() const;

    CalibrationStore store_;
    AppSettings settings_;
    int consoleIndex_ = 0;
    std::string typeId_;
    std::map<std::string, TimerPanel *> panels_;
    bool runPreTimer_ = false; // the running timer started with a pre-timer phase

    TimerController *controller_;
    PokePlus::Frame *frame_;
    QWidget *columns_; // RNG list · panel · Timer, shared by the console tabs
    QList<QWidget *> consolePages_;
    QComboBox *hardware_;
    QLineEdit *fixedRate_; // in place of hardware_ for a type with its own frame rate: greyed, shows that rate
    QDoubleSpinBox *customFps_;
    QListWidget *types_;
    QStackedWidget *stack_;
    QLabel *note_; // the section's note, when it is one sentence
    PokePlus::Details *noteDetails_; // its first sentence, the rest behind Details
    QPushButton *saveButton_;
    QLabel *saveState_;
    TimerDisplay *display_;
    ConsoleClockBox *consoleClock_;
    ConsoleClockBox *dsClock_;
    QTimer *nextTargetTimer_;
    QPushButton *updateButton_;
    QPushButton *startButton_;
    QLabel *outputLabel_;
    QTimer *messageTimer_;
    QLocalServer *server_ = nullptr;
    // Stretch taps (Field TinyMT): ms from the timer's zero, this run only
    std::vector<double> taps_;
    double timerZeroMs_ = 0;
    bool stretchTapsActive() const;
    void showTaps();
};

#endif // MAINWINDOW_HPP
