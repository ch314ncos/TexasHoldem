#pragma once

#include "GameEngine.hpp"
#include <QDialog>
#include <QMainWindow>
#include <QTimer>

class QLabel;
class QMenu;
class QProgressBar;
class QPushButton;
class QRadioButton;
class QSlider;
class QSpinBox;
class QStackedWidget;

//параметры нового турнира
class SettingsDialog : public QDialog {
    Q_OBJECT
    QSlider* botCountSlider_;
    QSpinBox* initialChipsSpinBox_;
    QSpinBox* bigBlindSpinBox_;
    QRadioButton* fixedBlindsRadio_;
    QRadioButton* increasingBlindsRadio_;
    QSlider* blindIntervalSlider_;
    QSlider* turnTimeSlider_;

public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    GameConfig createConfig() const;
};

//рисует стол, движок из Presentera
class TableWidget : public QWidget {
    Q_OBJECT
    const GameEngine* engine_ = nullptr;
    QMenu* menu_;
    QAction* random_;
    QAction* tight_;
    QAction* aggressive_;
    QAction* monteCarlo_;
    int selectedBot_ = -1;

    QRect botRect(int index) const;
    void drawPlayer(QPainter& painter, int index) const;
    QString playerInfo(int index) const;
    void drawPocket(QPainter& painter, int index, QRect box, bool showCards) const;
    void drawPlayerText(QPainter& painter, int index, QRect box, bool active) const;
    void drawDealer(QPainter& painter, QRect box) const;
    void drawBet(QPainter& painter, int index, QRect box) const;
    void drawHand(QPainter& painter, int index, QRect box) const;
    void selectStrategy(QAction* action);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

public:
    explicit TableWidget(QWidget* parent = nullptr);
    void setEngine(const GameEngine* engine);

signals:
    void strategyChangeRequested(int playerIndex, StrategyType type);
};

class ActionPanel : public QWidget {
    Q_OBJECT
    QPushButton* actionButtons_[static_cast<int>(ActionType::Count)];
    QSlider* betSlider_;
    QSpinBox* betSpinBox_;
    QProgressBar* timerBar_;
    int callAmount_ = 0;

    void chooseAction(int index);

public:
    explicit ActionPanel(QWidget* parent = nullptr);
    void setLegalActions(const LegalActions& legal);
    void setRemainingTime(int remaining, int total);

signals:
    void actionRequested(const Action& action);
};

class MainWindow : public QMainWindow {
    Q_OBJECT
    QStackedWidget* stackedWidget_;
    QWidget* mainMenu_;
    QWidget* gamePage_;
    TableWidget* tableWidget_;
    ActionPanel* actionPanel_;
    QLabel* message_;

    void openSettings();

public:
    MainWindow();
    void showMainMenu();
    void showGame();
    void showPauseMenu();
    bool showEliminationDialog();
    void showGameOver(bool isWinner);
    void showError(const QString& message);
    void setMessage(const QString& text);
    TableWidget* getTableWidget() const { return tableWidget_; }
    ActionPanel* getActionPanel() const { return actionPanel_; }

signals:
    void startGameRequested(const GameConfig& config);
    void pauseRequested();
    void resumeRequested();
    void endGameRequested();
    void exitRequested();
};

//связываем интерфейс и движок
class Presenter : public QObject {
    Q_OBJECT
    GameEngine* engine_ = nullptr;
    MainWindow* window_;
    QTimer stepTimer_;
    QTimer turnTimer_;
    int remainingTime_ = 0;
    bool eliminationShown_ = false;

    void updateView();
    void scheduleTurn();
    void playStep();
    void finishHand();
    void handleError(const Error& error);

private slots:
    void startGame(const GameConfig& config);
    void endGame();
    void exitApplication();
    void processStep();
    void submitAction(const Action& action);
    void updateTimer();
    void pauseGame();
    void resumeGame();
    void changeBotStrategy(int playerIndex, StrategyType type);

public:
    Presenter();
    ~Presenter() override;
    void run();
};
