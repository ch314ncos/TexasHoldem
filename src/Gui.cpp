#include "Gui.hpp"
#include <QApplication>//управл графическим приложением
#include <QObject>//базовая объектная система
#include <QButtonGroup>//объединяет кнопки действий
#include <QDialogButtonBox>//визуальный элемент интерфейса
#include <QFormLayout>
#include <QLabel>
#include <QComboBox>
#include <QMessageBox>
#include <QGroupBox>
#include <QPushButton>
#include <QCheckBox>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QSizePolicy>

namespace {
    const char* const actionNames[] = {
        "Fold", "Check", "Call", "Bet", "Raise", "All-in"
    };
    const char* const stages[] = {
        "Start", "Preflop", "Flop", "Turn", "River",
        "Showdown", "Hand complete", "Tournament over"
    };
    const char* const hands[] = {
        "High card", "One pair", "Two pair", "Three of a kind", "Straight",
        "Flush", "Full house", "Four of a kind", "Straight flush", "Royal flush"
    };

    //между раундами в BettingRound может оставаться старый индекс
    int currentPlayer(const GameEngine& engine) {
        GameStage stage = engine.getStage();
        const BettingRound& round = engine.getBettingRound();
        if (stage < GameStage::Preflop || stage > GameStage::River)
            return -1;
        if (round.isFinished())
            return -1;
        return round.getCurrentPlayerIndex();
    }

    QString playerName(int index) {
        if (index == 0)
            return "You";
        return QString("Bot %1").arg(index);
    }

    //для каждой карты создаём обычную надпись
    QLabel* addCard(QHBoxLayout* row) {
        QLabel* label = new QLabel;
        label->setFixedSize(54, 72);
        label->setAlignment(Qt::AlignCenter);
        row->addWidget(label);
        return label;
    }

    void showCard(QLabel* label, const Card& card) {
        const char* ranks[] = {"", "", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"};
        const char* suits[] = {"♣︎", "♦︎", "♥︎", "♠︎"};
        QString text = ranks[static_cast<int>(card.rank_)];
        text += suits[static_cast<int>(card.suit_)];
        label->setText(text);
        if (card.suit_ == Suit::Hearts || card.suit_ == Suit::Diamonds)
            label->setStyleSheet("background: white; color: #c42027; font: bold 20px;");
        else
            label->setStyleSheet("background: white; color: black; font: bold 20px;");
    }
}

//Параметры турнира

namespace {
    QSpinBox* addNumber(QFormLayout* form, const QString& title, int min, int max, int value) {
        QSpinBox* field = new QSpinBox;
        field->setRange(min, max);
        field->setValue(value);
        form->addRow(title, field);
        return field;
    }
}

SettingsDialog::SettingsDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("New tournament");
    setMinimumWidth(360);
    QFormLayout* form = new     QFormLayout(this);
    botCount_ = addNumber(form, "Opponents", GameConfig::MIN_BOTS, GameConfig::MAX_BOTS, 3);
    initialChips_ = addNumber(form, "Starting chips", 2, 1000000, 1000);
    initialChips_->setSingleStep(100);
    bigBlind_ = addNumber(form, "Big blind", 2, 1000000, 20);
    bigBlind_->setSingleStep(2);

    increasingBlinds_ = new QCheckBox("Double blinds");
    form->addRow(increasingBlinds_);
    blindInterval_ = addNumber(form, "Hands per blind level", 1, 30, 10);
    blindInterval_->setEnabled(false);
    connect(increasingBlinds_, &QCheckBox::toggled, blindInterval_, &QSpinBox::setEnabled);
    turnTime_ = addNumber(form, "Turn time (seconds)", 5, 90, 20);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Start");
    buttons->button(QDialogButtonBox::Cancel)->setText("Back");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    form->addRow(buttons);
}

GameConfig SettingsDialog::createConfig() const {
    int blind = bigBlind_->value();
    if (blind % 2 != 0 || blind > initialChips_->value())
        throw ConfigurationError("The big blind must be even and cannot exceed the starting stack.");///
    int interval = 0;
    if (increasingBlinds_->isChecked())
        interval = blindInterval_->value();

    unsigned int seed = QRandomGenerator::global()->generate();
    return GameConfig(botCount_->value(), initialChips_->value(),
                      blind, interval, turnTime_->value(), seed);
}

//Покерный стол

TableWidget::TableWidget(QWidget* parent) : QWidget(parent) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    QFrame* field = new QFrame;//виджет рамка
    field->setStyleSheet("QFrame#field {background: #207342;} QLabel {color: white; font-size: 15px;}");
    field->setObjectName("field");
    layout->setContentsMargins(0, 0, 0, 0);//внутр отступы убрали
    layout->addWidget(field);
    QVBoxLayout* table = new QVBoxLayout(field);
    QHBoxLayout* bots = new QHBoxLayout;
    table->addLayout(bots);

    //один раз создаём места для всех, лишние потом скрываем
    for (int i = 0; i < GameConfig::MAX_PLAYERS; ++i) {
        seats_[i] = new QGroupBox;//создаем внутри отдельные контейнеры интерфейса
        seats_[i]->setFixedWidth(205);
        QVBoxLayout* seat = new QVBoxLayout(seats_[i]);//для текущего места создаем компановщик
        QHBoxLayout* cards = new QHBoxLayout;
        pocket_[i][0] = addCard(cards);
        pocket_[i][1] = addCard(cards);
        
        dealer_[i]=new QLabel("D");
        dealer_[i]->setFixedSize(24,24);
        dealer_[i]->setAlignment(Qt::AlignCenter);
        dealer_[i]->setStyleSheet(
            "background:yellow;color : black;"
            "border-radius : 12px; font-weight:bold;");//превратили квадрат в кргу
        QSizePolicy policy = dealer_[i]->sizePolicy();
        policy.setRetainSizeWhenHidden(true);//сохраняем место под метку
        dealer_[i]->setSizePolicy(policy);

        cards->addWidget(dealer_[i]);
        dealer_[i]->hide();//скрываем изначально

        info_[i] = new QLabel;//текст информация игрока
        info_[i]->setAlignment(Qt::AlignCenter);
        info_[i]->setMinimumHeight(57);
        seat->addLayout(cards);
        seat->addWidget(info_[i]);
        if (i > 0) {//для ботов
            QComboBox* box = new QComboBox;
            //порядок такой же как в StrategyType
            box->addItem("Random");
            box->addItem("Tight");
            box->addItem("Aggressive");
            box->addItem("Monte Carlo");
            strategies_[i - 1] = box;
            seat->addWidget(box);
            bots->addWidget(seats_[i]);
            connect(box, &QComboBox::activated, this, &TableWidget::selectStrategy);
        }
    }

    table->addStretch();
    pot_ = new QLabel;//банк
    pot_->setStyleSheet("font: bold 20px;");
    pot_->setAlignment(Qt::AlignCenter);
    table->addWidget(pot_);
    QHBoxLayout* row = new QHBoxLayout;
    row->addStretch();
    for (int i = 0; i < PokerConstants::BOARD_CARDS; ++i)
        board_[i] = addCard(row);//раскладываем карты
    row->addStretch();
    table->addLayout(row);
    summary_ = new QLabel;//какая раздача, стадии игрыюю
    summary_->setAlignment(Qt::AlignCenter);
    table->addWidget(summary_);
    table->addStretch();
    table->addWidget(seats_[0], 0, Qt::AlignCenter);//добавили блок человека
}

void TableWidget::setEngine(const GameEngine* engine) {
    engine_ = engine;
    for (int i = 1; i <= GameConfig::MAX_BOTS; ++i) {
        seats_[i]->setVisible(engine_ && i <= engine_->getConfig().getBotCount());
        strategies_[i - 1]->setCurrentIndex(0);
    }
}

void TableWidget::refresh() {
    const GameTable& table = engine_->getTable();
    int number = engine_->getCompletedHands();
    if (engine_->getStage() < GameStage::HandFinished)
        ++number;
    int blind = engine_->getCurrentBigBlind();
    QString stage = stages[static_cast<int>(engine_->getStage())];
    summary_->setText(QString("Hand %1    •    %2    •    Blinds %3 / %4")
        .arg(number).arg(stage).arg(blind / 2).arg(blind));
    pot_->setText("Pot  " + QString::number(engine_->getPotManager().getTotalPot()));

    const Array<Card>& cards = table.getCommunityCards();
    for (int i = 0; i < PokerConstants::BOARD_CARDS; ++i) {
        if (i < cards.size())
            showCard(board_[i], cards[i]);
        else {
            board_[i]->clear();
            board_[i]->setStyleSheet("border: 1px solid #87b79f;");
        }
    }
    for (int i = 0; i < table.getPlayerCount(); ++i)
        updatePlayer(i);
}

void TableWidget::selectStrategy(int choice) {
    if (!engine_ || engine_->isPaused())
        return;

    //sender() показывает, в каком списке выбрали стратегию
    int bot = 0;
    for (int i = 0; i < engine_->getConfig().getBotCount(); ++i) {
        if (sender() == strategies_[i] && strategies_[i]->isEnabled())
            bot = i + 1;
    }
    if (bot > 0)
        emit strategyChangeRequested(bot, static_cast<StrategyType>(choice));
}

void TableWidget::updatePlayer(int index) {
    const GameTable& table = engine_->getTable();
    const Player* player = table.getPlayer(index);
    PlayerStatus status = player->getStatus();
    bool inHand = status == PlayerStatus::Active || status == PlayerStatus::AllIn;
    bool showdown = engine_->getStage() == GameStage::Showdown;
    //у нас карты всегда открыты, у ботов только при вскрытии
    bool visible = index == 0 || (showdown && inHand && table.countInHandPlayers() > 1);
    if (index > 0)
        strategies_[index - 1]->setEnabled(status != PlayerStatus::Eliminated);

    if (currentPlayer(*engine_) == index)
        seats_[index]->setStyleSheet("QGroupBox {background: #174e34; border: 2px solid yellow;}");
    else
        seats_[index]->setStyleSheet("QGroupBox {background: #174e34; border: 2px solid #86b69f;}");

    const Array<Card>& cards = player->getPocketCards();
    for (int i = 0; i < 2; ++i) {
        QLabel* label = pocket_[index][i];
        label->setVisible(i < cards.size());
        if (i < cards.size() && visible)
            showCard(label, cards[i]);
        else {
            label->setText("?");
            label->setStyleSheet("background: darkblue; color: white; font-size: 20px;");
        }
    }

    QString name = playerName(index);
    dealer_[index]->setVisible(index == table.getDealerIndex());
    
    QString state = "Bet " + QString::number(player->getRoundBet());
    if (status == PlayerStatus::Folded)
        state = "Folded";
    else if (status == PlayerStatus::Eliminated)
        state = "Eliminated";
    else if (status == PlayerStatus::AllIn)
        state = "All-in " + QString::number(player->getRoundBet());

    //до флопа ещё не хватает карт
    if (visible && inHand && cards.size() == 2 && table.getCommunityCards().size() >= 3) {
        HandEvaluator evaluator;
        HandRank hand = evaluator.evaluate(cards, table.getCommunityCards());
        state += "\n";
        state += hands[static_cast<int>(hand.getCategory())];
    }
    info_[index]->setText(name + "    " + QString::number(player->getChips()) + "\n" + state);
}

//Панель действий

ActionPanel::ActionPanel(QWidget* parent) : QWidget(parent) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* values = new QHBoxLayout;
    betSpinBox_ = new QSpinBox;
    betSpinBox_->setMinimumWidth(118);
    timeLabel_ = new QLabel;
    values->addWidget(new QLabel("Bet to"));
    values->addWidget(betSpinBox_);
    values->addStretch();
    values->addWidget(timeLabel_);
    layout->addLayout(values);

    QHBoxLayout* row = new QHBoxLayout;
    //номер кнопки совпадает с номером действия в ActionType
    QButtonGroup* group = new QButtonGroup(this);
    for (int i = 0; i < static_cast<int>(ActionType::Count); ++i) {
        actionButtons_[i] = new QPushButton(actionNames[i]);
        group->addButton(actionButtons_[i], i);
        row->addWidget(actionButtons_[i], 1);
    }
    connect(group, &QButtonGroup::idClicked, this, &ActionPanel::chooseAction);
    layout->addLayout(row);
}

void ActionPanel::setLegalActions(const LegalActions& legal) {
    for (int i = 0; i < static_cast<int>(ActionType::Count); ++i)
        actionButtons_[i]->setEnabled(legal[static_cast<ActionType>(i)]);

    callAmount_ = legal.getCallAmount();
    QString call = "Call";
    if (legal[ActionType::Call])
        call += " " + QString::number(callAmount_);
    actionButtons_[static_cast<int>(ActionType::Call)]->setText(call);

    bool canBet = legal[ActionType::Bet] || legal[ActionType::Raise];
    betSpinBox_->setEnabled(canBet);
    //ставка за весь круг с учётом уже поставленных фишек
    int minimum = 0;
    int maximum = 0;
    if (canBet) {
        minimum = legal.getMinRaiseTo();
        maximum = legal.getMaxRaiseTo();
    }
    betSpinBox_->setRange(minimum, maximum);
    betSpinBox_->setValue(minimum);
}

void ActionPanel::chooseAction(int index) {
    ActionType type = static_cast<ActionType>(index);
    int amount = 0;
    if (type == ActionType::Call)
        amount = callAmount_;
    if (type == ActionType::Bet || type == ActionType::Raise)
        amount = betSpinBox_->value();
    emit actionRequested(Action(type, amount));
}

void ActionPanel::setRemainingTime(int remaining) {
    if (remaining > 0)
        timeLabel_->setText(QString("Your turn  ·  %1 s").arg(remaining));
    else
        timeLabel_->setText("Waiting");
}

//Главное окно

MainWindow::MainWindow() {
    setWindowTitle("Texas Hold’em");
    resize(950, 700);
    //в одном окне переключаем меню и игру
    stackedWidget_ = new QStackedWidget(this);//контэйнер - отображаем одну страницу в конкр момент времени
    setCentralWidget(stackedWidget_);

    mainMenu_ = new QWidget;
    QVBoxLayout* menu = new QVBoxLayout(mainMenu_);//компоновщик
    menu->setSpacing(15);
    QLabel* title = new QLabel("<h1>Texas Hold’em</h1>");
    QPushButton* start = new QPushButton("New tournament");
    QPushButton* quit = new QPushButton("Exit");
    start->setFixedSize(200, 36);
    quit->setFixedSize(200, 36);
    menu->addStretch();
    menu->addWidget(title, 0, Qt::AlignCenter);

    menu->addWidget(start, 0, Qt::AlignCenter);// 0 - кэф растяжения
    menu->addWidget(quit, 0, Qt::AlignCenter);//AlignCenter - выравнивание отдельного виджета
    menu->addStretch();

    gamePage_ = new QWidget;
    QVBoxLayout* game = new QVBoxLayout(gamePage_);
    game->setContentsMargins(10, 6, 10, 6);//внутренние отступы
    QHBoxLayout* header = new QHBoxLayout;
    QLabel* logo = new QLabel("Texas Hold’em");
    message_ = new QLabel;
    message_->setAlignment(Qt::AlignCenter);
    message_->setWordWrap(true);//перенос текста по словам
    message_->setMinimumHeight(36);
    message_->setTextFormat(Qt::PlainText);//воспринимай элементы как обычный текст
    QPushButton* pause = new QPushButton("Pause");
    header->addWidget(logo);
    header->addWidget(message_, 1);
    header->addWidget(pause);
    tableWidget_ = new TableWidget;
    actionPanel_ = new ActionPanel;
    game->addLayout(header);//добавили компановщик в компанвщик
    game->addWidget(tableWidget_, 1);
    game->addWidget(actionPanel_);
    stackedWidget_->addWidget(mainMenu_);
    stackedWidget_->addWidget(gamePage_);

    connect(start, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(quit, &QPushButton::clicked, this, &MainWindow::exitRequested);
    connect(pause, &QPushButton::clicked, this, &MainWindow::pauseRequested);
    showMainMenu();
}

void MainWindow::openSettings() {
    SettingsDialog settings(this);
    bool started = false;
    while (!started && settings.exec() == QDialog::Accepted) {//пользователь подвердил настройки
        try {
            GameConfig config = settings.createConfig();
            emit startGameRequested(config);
            started = true;
        }
        catch (const Error& error) {
            showError(QString::fromUtf8(error.what()));
        }
    }
}

void MainWindow::showMainMenu() {
    stackedWidget_->setCurrentWidget(mainMenu_);
}

void MainWindow::showGame() {
    stackedWidget_->setCurrentWidget(gamePage_);
    setMessage("Choose a strategy below each bot");
}

void MainWindow::setMessage(const QString& text) {
    message_->setText(text);
}

void MainWindow::showPauseMenu() {
    QMessageBox box(this);
    box.setWindowTitle("Pause");
    box.setText("Tournament paused");
    QPushButton* resume = box.addButton("Resume", QMessageBox::RejectRole);
    box.setDefaultButton(resume);
    QPushButton* leave = box.addButton("Main menu", QMessageBox::AcceptRole);
    box.exec();
    if (box.clickedButton() == leave)
        emit endGameRequested();
    else
        emit resumeRequested();
}

bool MainWindow::showEliminationDialog() {
    QMessageBox box(this);
    box.setWindowTitle("Eliminated");
    box.setText("You are out of chips. Keep watching the tournament?");
    QPushButton* watch = box.addButton("Watch", QMessageBox::AcceptRole);
    box.addButton("Main menu", QMessageBox::RejectRole);
    box.exec();
    return box.clickedButton() == watch;
}

void MainWindow::showGameOver(bool isWinner) {
    QString result = "Tournament over";
    if (isWinner)
        result = "You won the tournament!";
    QMessageBox::information(this, result, result + "\n" + message_->text());
}

void MainWindow::showError(const QString& message) {
    QMessageBox::warning(this, "Error", message);
}

//Presenter

Presenter::Presenter() {
    window_ = new MainWindow;
    //после каждого шага заново решаем чей ход
    stepTimer_.setSingleShot(true);
    turnTimer_.setInterval(1000);
    turnTimer_.setTimerType(Qt::PreciseTimer);
    connect(&stepTimer_, &QTimer::timeout, this, &Presenter::processStep);
    connect(&turnTimer_, &QTimer::timeout, this, &Presenter::updateTimer);
    connect(window_, &MainWindow::startGameRequested, this, &Presenter::startGame);
    connect(window_, &MainWindow::pauseRequested, this, &Presenter::pauseGame);
    connect(window_, &MainWindow::resumeRequested, this, &Presenter::resumeGame);
    connect(window_, &MainWindow::endGameRequested, this, &Presenter::endGame);
    connect(window_, &MainWindow::exitRequested, this, &Presenter::exitApplication);
    connect(window_->getActionPanel(), &ActionPanel::actionRequested, this, &Presenter::submitAction);
    connect(window_->getTableWidget(), &TableWidget::strategyChangeRequested,
        this, &Presenter::changeBotStrategy);
}

Presenter::~Presenter() {
    endGame();
    delete window_;
}

void Presenter::run() {
    window_->show();
}

void Presenter::startGame(const GameConfig& config) {
    endGame();
    try {
        engine_ = new GameEngine(config);
        engine_->startGame();
        eliminationShown_ = false;
        window_->getTableWidget()->setEngine(engine_);
        window_->showGame();
        scheduleTurn();//запланировать какая стадия игры 
    }
    catch (const Error& error) {
        handleError(error);
    }
}

void Presenter::endGame() {
    stepTimer_.stop();
    turnTimer_.stop();
    remainingTime_ = 0;
    window_->getTableWidget()->setEngine(nullptr);
    delete engine_;
    engine_ = nullptr;
    window_->showMainMenu();
}

void Presenter::exitApplication() {
    endGame();
    QApplication::quit();//завершение приложения
}

void Presenter::handleError(const Error& error) {  
    endGame();
    window_->showError(QString::fromUtf8(error.what()));
}

void Presenter::updateView() {
    ActionPanel* panel = window_->getActionPanel();
    if (currentPlayer(*engine_) == 0)
        panel->setLegalActions(engine_->getBettingRound().getLegalActions());
    else
        panel->setLegalActions(LegalActions());
    panel->setRemainingTime(remainingTime_);
    window_->getTableWidget()->refresh();
}

//один таймер ждёт человека, второй запускает следующий шаг движка
void Presenter::scheduleTurn() {
    turnTimer_.stop();//время чеоовека
    stepTimer_.stop();
    remainingTime_ = 0;
    GameStage stage = engine_->getStage();
    if (currentPlayer(*engine_) == 0) {
        remainingTime_ = engine_->getConfig().getTurnTime();
        turnTimer_.start();
    }
    else if (stage == GameStage::Showdown)
        stepTimer_.start(3000);
    else if (stage == GameStage::HandFinished)
        stepTimer_.start(2400);
    else if (stage != GameStage::GameFinished)
        stepTimer_.start(850);
    updateView();
}

//после распределения банка очищаем карты и ставки
//сравниваем остатки фишек до и после выплаты
void Presenter::finishHand() {
    const GameTable& table = engine_->getTable();
    int before[GameConfig::MAX_PLAYERS] = {};
    for (int i = 0; i < table.getPlayerCount(); ++i)
        before[i] = table.getPlayer(i)->getChips();

    engine_->makeStep();

    QString result = "Payouts";
    if (engine_->getStage() == GameStage::GameFinished) {
        for (int i = 0; i < table.getPlayerCount(); ++i) {
            if (table.getPlayer(i)->getChips() > 0)
                result = "Winner — " + playerName(i) + "\nPayouts";
        }
    }
    for (int i = 0; i < table.getPlayerCount(); ++i) {
        int amount = table.getPlayer(i)->getChips() - before[i];
        if (amount > 0)
            result += QString("   %1 +%2").arg(playerName(i)).arg(amount);
    }
    window_->setMessage(result);
    bool out = table.getPlayer(0)->getStatus() == PlayerStatus::Eliminated;
    if (engine_->getStage() == GameStage::GameFinished) {
        updateView();
        window_->showGameOver(!out);
        endGame();
    }
    else if (out && !eliminationShown_) {
        updateView();
        eliminationShown_ = true;
        if (!window_->showEliminationDialog())
            endGame();
    }
}

//движок за один шаг либо делает ход, либо меняет этап
void Presenter::playStep() {
    int index = currentPlayer(*engine_);
    Action action = engine_->makeStep();
    GameStage stage = engine_->getStage();

    if (action.getType() != ActionType::None) {
        int type = static_cast<int>(action.getType());
        QString message = playerName(index) + "  ·  " + actionNames[type];
        if (action.getAmount() > 0)
            message += " " + QString::number(action.getAmount());
        window_->setMessage(message);
    }
    else if (stage == GameStage::Showdown && engine_->getTable().countInHandPlayers() == 1)
        window_->setMessage("Everyone else folded");
    else
        window_->setMessage(stages[static_cast<int>(stage)]);
}

void Presenter::processStep() {
    if (!engine_ || engine_->isPaused())
        return;

    try {
        if (engine_->getStage() == GameStage::Showdown)
            finishHand();
        else
            playStep();

        //после конца турнира движок уже удалён
        if (engine_)
            scheduleTurn();
    }
    catch (const Error& error) {
        handleError(error);
    }
}

void Presenter::submitAction(const Action& action) {
    if (!engine_ || engine_->isPaused() || currentPlayer(*engine_) != 0)
        return;

    turnTimer_.stop();
    try {
        Action move = action;
        if (action.getType() == ActionType::AllIn)
            move = Action(ActionType::AllIn, engine_->getTable().getPlayer(0)->getChips());
        engine_->submitHumanAction(move);
        processStep();
    }
    catch (const Error& error) {
        handleError(error);
    }
}

void Presenter::updateTimer() {
    if (!engine_ || engine_->isPaused() || remainingTime_ <= 0)
        return;
    --remainingTime_;
    window_->getActionPanel()->setRemainingTime(remainingTime_);
    //время вышло, автоматически сбрасываем карты
    if (remainingTime_ == 0)
        submitAction(Action(ActionType::Fold, 0));
}

void Presenter::pauseGame() {
    if (!engine_ || engine_->isPaused())
        return;
    turnTimer_.stop();
    stepTimer_.stop();
    engine_->pauseGame();
    window_->showPauseMenu();
}

void Presenter::resumeGame() {
    if (!engine_ || !engine_->isPaused())
        return;
    engine_->resumeGame();
    if (remainingTime_ > 0)
        turnTimer_.start();
    else
        scheduleTurn();
}

void Presenter::changeBotStrategy(int playerIndex, StrategyType type) {
    if (!engine_ || engine_->isPaused())
        return;
    try {
        engine_->setBotStrategy(playerIndex, type);
    }
    catch (const Error& error) {
        handleError(error);
    }
}