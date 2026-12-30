#pragma once

#include "GameEngine.hpp"
#include <QDialog>
#include <QMainWindow>
#include <QTimer>

class QLabel;
class QComboBox;
class QGroupBox;
class QPushButton;
class QCheckBox;
class QSpinBox;
class QStackedWidget;

//параметры нового турнира
class SettingsDialog : public QDialog {
    Q_OBJECT
    QSpinBox* botCount_;
    QSpinBox* initialChips_;
    QSpinBox* bigBlind_;
    QCheckBox* increasingBlinds_;
    QSpinBox* blindInterval_;
    QSpinBox* turnTime_;

public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    GameConfig createConfig() const;
};

//рисует стол, движок из Presentera
class TableWidget : public QWidget {
    Q_OBJECT
    const GameEngine* engine_ = nullptr;
    QComboBox* strategies_[GameConfig::MAX_BOTS];

    QGroupBox* seats_[GameConfig::MAX_PLAYERS];
    QLabel* info_[GameConfig::MAX_PLAYERS];
    QLabel*dealer_[GameConfig::MAX_PLAYERS];
    QLabel* pocket_[GameConfig::MAX_PLAYERS][2];
    QLabel* board_[PokerConstants::BOARD_CARDS];
    QLabel* summary_;
    QLabel* pot_;

    void selectStrategy(int choice);
    void updatePlayer(int index);

public:
    explicit TableWidget(QWidget* parent = nullptr);
    void setEngine(const GameEngine* engine);
    void refresh();

signals:
    void strategyChangeRequested(int playerIndex, StrategyType type);
};

class ActionPanel : public QWidget {
    Q_OBJECT
    QPushButton* actionButtons_[static_cast<int>(ActionType::Count)];
    QSpinBox* betSpinBox_;
    QLabel* timeLabel_;
    int callAmount_ = 0;

    void chooseAction(int index);

public:
    explicit ActionPanel(QWidget* parent = nullptr);
    void setLegalActions(const LegalActions& legal);
    void setRemainingTime(int remaining);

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