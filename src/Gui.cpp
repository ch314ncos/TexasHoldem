#include "Gui.hpp"
#include <QApplication>//управл графическим приложением
#include <QObject>//базовая объектная система
#include <QButtonGroup>//объединяет кнопки действий
#include <QDialogButtonBox>//визуальный элемент интерфейса
#include <QFormLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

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

    //один масштаб по обеим осям, чтобы карты не растягивались
    QTransform tableTransform(int width, int height) {
        //рисуем как на столе 1000 на 490, потом подгоняем под окно
        double scaleX = width / 1000.0;
        double scaleY = height / 490.0;
        double scale = qMin(scaleX, scaleY);
        double left = (width - 1000 * scale) / 2;
        double top = (height - 490 * scale) / 2;

        QTransform transform;
        transform.translate(left, top);
        transform.scale(scale, scale);
        return transform;
    }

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

    void drawTextCentered(QPainter& painter, QRect rect, const QString& value,
        int size, QColor color, bool bold = false) {
        QFont font = painter.font();
        font.setPixelSize(size);
        font.setBold(bold);
        painter.setFont(font);
        painter.setPen(color);
        painter.drawText(rect, Qt::AlignCenter, value);
    }

    int pocketCardWidth(int index) {
        if (index == 0)
            return 65;
        return 42;
    }

    void drawCard(QPainter& painter, int x, int y, int width, const Card& card, bool hidden) {
        QRect rect(x, y, width, width * 96 / 70);
        painter.setPen(Qt::black);

        if (hidden) {
            painter.setBrush(Qt::darkBlue);
            painter.drawRect(rect);
            drawTextCentered(painter, rect, "?", 20, Qt::white);
        }
        else {
            painter.setBrush(Qt::white);
            painter.drawRect(rect);
            const char* ranks[] = { "", "", "2", "3", "4", "5", "6", "7", "8",
                                   "9", "10", "J", "Q", "K", "A" };
            const char* suits[] = { "♣︎", "♦︎", "♥︎", "♠︎" };
            QString value = ranks[static_cast<int>(card.rank_)];
            value += suits[static_cast<int>(card.suit_)];
            QColor color = Qt::black;
            if (card.suit_ == Suit::Hearts || card.suit_ == Suit::Diamonds)
                color = Qt::red;
            drawTextCentered(painter, rect, value, width / 3, color, true);
        }
    }
}

//Параметры турнира

namespace {
    QSlider* addSlider(QFormLayout* form, const QString& title, int min, int max, int value) {
        QSlider* slider = new QSlider(Qt::Horizontal);
        slider->setRange(min, max);
        slider->setValue(value);
        QLabel* number = new QLabel(QString::number(value));
        number->setFixedWidth(32);
        QHBoxLayout* row = new QHBoxLayout;
        row->addWidget(slider);
        row->addWidget(number);
        form->addRow(title, row);
        //у setNum есть варианты для int и double, ползунок даёт int
        QObject::connect(slider, &QSlider::valueChanged, number, qOverload<int>(&QLabel::setNum));
        return slider;
    }
}

SettingsDialog::SettingsDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("New tournament");
    setMinimumWidth(440);
    QFormLayout* form = new QFormLayout(this);
    form->setContentsMargins(26, 24, 26, 24);
    form->setSpacing(17);
    botCountSlider_ = addSlider(form, "Opponents", GameConfig::MIN_BOTS, GameConfig::MAX_BOTS, 3);
    initialChipsSpinBox_ = new QSpinBox;
    initialChipsSpinBox_->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    initialChipsSpinBox_->setRange(2, 1000000);
    initialChipsSpinBox_->setValue(1000);
    initialChipsSpinBox_->setSingleStep(100);
    form->addRow("Starting chips", initialChipsSpinBox_);
    bigBlindSpinBox_ = new QSpinBox;
    bigBlindSpinBox_->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    bigBlindSpinBox_->setRange(2, 1000000);
    bigBlindSpinBox_->setSingleStep(2);
    bigBlindSpinBox_->setValue(20);
    form->addRow("Big blind", bigBlindSpinBox_);

    fixedBlindsRadio_ = new QRadioButton("Fixed");
    increasingBlindsRadio_ = new QRadioButton("Increasing");
    fixedBlindsRadio_->setChecked(true);
    QHBoxLayout* row = new QHBoxLayout;
    row->addWidget(fixedBlindsRadio_);
    row->addWidget(increasingBlindsRadio_);
    form->addRow("Blinds", row);
    blindIntervalSlider_ = addSlider(form, "Hands per blind level", 1, 30, 10);
    blindIntervalSlider_->setEnabled(false);
    connect(increasingBlindsRadio_, &QRadioButton::toggled, blindIntervalSlider_, &QSlider::setEnabled);
    turnTimeSlider_ = addSlider(form, "Turn time (seconds)", 5, 90, 20);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Start");
    buttons->button(QDialogButtonBox::Cancel)->setText("Back");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    form->addRow(buttons);
}

GameConfig SettingsDialog::createConfig() const {
    int blind = bigBlindSpinBox_->value();
    if (blind % 2 != 0 || blind > initialChipsSpinBox_->value())
        throw ConfigurationError("The big blind must be even and cannot exceed the starting stack.");
    int interval = 0;
    if (increasingBlindsRadio_->isChecked())
        interval = blindIntervalSlider_->value();

    unsigned int seed = QRandomGenerator::global()->generate();
    return GameConfig(botCountSlider_->value(), initialChipsSpinBox_->value(),
                      blind, interval, turnTimeSlider_->value(), seed);
}

//Покерный стол

TableWidget::TableWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(760, 372);

    menu_ = new QMenu(this);
    random_ = menu_->addAction("Random");
    tight_ = menu_->addAction("Tight");
    aggressive_ = menu_->addAction("Aggressive");
    monteCarlo_ = menu_->addAction("Monte Carlo");
    connect(menu_, &QMenu::triggered, this, &TableWidget::selectStrategy);
}

void TableWidget::setEngine(const GameEngine* engine) {
    menu_->close();
    selectedBot_ = -1;
    engine_ = engine;
    update();
}

//и для рисования, и для клика используем один прямник
QRect TableWidget::botRect(int index) const {
    int count = engine_->getTable().getPlayerCount() - 1;
    int boxWidth = 228;
    int gap = 16;
    int totalWidth = count * boxWidth + (count - 1) * gap;
    int left = (1000 - totalWidth) / 2;
    int x = left + (index - 1) * (boxWidth + gap);
    return QRect(x, 12, boxWidth, 90);
}

void TableWidget::mousePressEvent(QMouseEvent* event) {
    if (!engine_ || engine_->isPaused() || event->button() != Qt::LeftButton)
        return;

    //переводим координаты клика из окна на стол
    QTransform transform = tableTransform(width(), height());
    QPoint click = transform.inverted().map(event->pos());
    const GameTable& table = engine_->getTable();
    for (int i = 1; i < table.getPlayerCount(); ++i) {
        const Player* bot = table.getPlayer(i);
        if (botRect(i).contains(click) && bot->getStatus() != PlayerStatus::Eliminated) {
            selectedBot_ = i;
            menu_->popup(event->globalPosition().toPoint());
        }
    }
}

void TableWidget::selectStrategy(QAction* action) {
    if (!engine_ || selectedBot_ < 1)
        return;

    if (action == random_)
        emit strategyChangeRequested(selectedBot_, StrategyType::RandomStrategy);
    else if (action == tight_)
        emit strategyChangeRequested(selectedBot_, StrategyType::TightStrategy);
    else if (action == aggressive_)
        emit strategyChangeRequested(selectedBot_, StrategyType::AggressiveStrategy);
    else if (action == monteCarlo_)
        emit strategyChangeRequested(selectedBot_, StrategyType::MonteCarloStrategy);
}

QString TableWidget::playerInfo(int index) const {
    const Player* player = engine_->getTable().getPlayer(index);
    PlayerStatus status = player->getStatus();
    if (status == PlayerStatus::Eliminated)
        return "Eliminated";
    if (status == PlayerStatus::Folded)
        return "Folded";
    if (status == PlayerStatus::AllIn)
        return "All-in";

    if (index == 0) {
        if (currentPlayer(*engine_) == 0)
            return "Your turn";
        return "In hand";
    }

    //все игроки кроме нулевого у нас боты
    const BotPlayer* bot = static_cast<const BotPlayer*>(player);
    QString strategy = bot->getStrategyName();
    return strategy + " ▾";
}

void TableWidget::drawPlayer(QPainter& painter, int index) const {
    const GameTable& table = engine_->getTable();
    const Player* player = table.getPlayer(index);
    bool active = currentPlayer(*engine_) == index;
    bool folded = player->getStatus() == PlayerStatus::Folded;
    bool out = player->getStatus() == PlayerStatus::Eliminated;

    //у нас карты всегда открыты, у ботов только при вскрытии
    bool showdown = engine_->getStage() == GameStage::Showdown;
    bool showCards = index == 0 || (showdown && !folded && table.countInHandPlayers() > 1);

    QRect box;
    if (index == 0)
        box = QRect(348, 360, 304, 118);
    else
        box = botRect(index);

    painter.save();
    painter.setBrush(QColor(30, 75, 52));
    if (active)
        painter.setPen(QPen(Qt::yellow, 3));
    else
        painter.setPen(Qt::white);
    painter.drawRect(box);

    if (folded || out)
        painter.setOpacity(0.70);
    drawPocket(painter, index, box, showCards);
    drawPlayerText(painter, index, box, active);
    painter.restore();

    if (index == table.getDealerIndex())
        drawDealer(painter, box);
    if (player->getRoundBet() > 0)
        drawBet(painter, index, box);
    if (showCards && !folded && !out)
        drawHand(painter, index, box);
}

void TableWidget::drawPocket(QPainter& painter, int index, QRect box, bool showCards) const {
    const Player* player = engine_->getTable().getPlayer(index);
    const Array<Card, PokerConstants::POCKET_CARDS>& cards = player->getPocketCards();
    int cardWidth = pocketCardWidth(index);
    int cardHeight = cardWidth * 96 / 70;
    int x = box.left() + 10;
    int y = box.top() + (box.height() - cardHeight) / 2;
    for (int i = 0; i < cards.size(); ++i) {
        drawCard(painter, x, y, cardWidth, cards[i], !showCards);
        x += cardWidth + 5;
    }
}

void TableWidget::drawPlayerText(QPainter& painter, int index, QRect box, bool active) const {
    //имя, фишки и статус справа от двух карт
    int x = box.left() + 10 + 2 * pocketCardWidth(index) + 9;
    int y = box.top() + 8;
    if (index == 0) {
        y = box.top() + 14;
    }
    int area = box.right() - x - 4;
    QString name = playerName(index);
    QColor color = Qt::white;
    if (active) {
        name += "  •";
        color = Qt::yellow;
    }
    int chips = engine_->getTable().getPlayer(index)->getChips();
    drawTextCentered(painter, QRect(x, y, area, 22), name, 16, color, true);
    drawTextCentered(painter, QRect(x, y + 22, area, 28), QString::number(chips), 22, Qt::white, true);
    drawTextCentered(painter, QRect(x, y + 51, area, 22), playerInfo(index), 14, Qt::white);
}

void TableWidget::drawDealer(QPainter& painter, QRect box) const {
    QPoint center(box.left() + 5, box.top() + 5);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::yellow);
    painter.drawEllipse(center, 14, 14);
    QRect label(center.x() - 14, center.y() - 14, 28, 28);
    drawTextCentered(painter, label, "D", 15, Qt::black, true);
}

void TableWidget::drawBet(QPainter& painter, int index, QRect box) const {
    int amount = engine_->getTable().getPlayer(index)->getRoundBet();
    QRect label(box.center().x() - 70, 112, 140, 28);
    if (index == 0)
        label = QRect(box.right() - 3, 375, 140, 28);
    drawTextCentered(painter, label, "Bet " + QString::number(amount), 15, Qt::white);
}

void TableWidget::drawHand(QPainter& painter, int index, QRect box) const {
    const GameTable& table = engine_->getTable();
    const Player* player = table.getPlayer(index);
    //до флопа ещё не хватает карт
    if (table.getCommunityCards().size() < 3 || player->getPocketCards().size() != 2)
        return;

    HandEvaluator evaluator;
    HandRank hand = evaluator.evaluate(player->getPocketCards(), table.getCommunityCards());
    int category = static_cast<int>(hand.getCategory());
    if (index == 0)
        drawTextCentered(painter, QRect(345, 315, 310, 32), hands[category], 19, Qt::yellow, true);
    else
        drawTextCentered(painter, QRect(box.left(), 144, box.width(), 23), hands[category], 15, Qt::yellow, true);
}

void TableWidget::paintEvent(QPaintEvent*) {
    if (!engine_)
        return;
    QPainter painter(this);
    painter.fillRect(rect(), QColor(32, 115, 66));
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setTransform(tableTransform(width(), height()));
    const GameTable& table = engine_->getTable();
    const Array<Card, PokerConstants::BOARD_CARDS>& board = table.getCommunityCards();
    QColor gold(Qt::yellow);

    int number = engine_->getCompletedHands();
    if (engine_->getStage() < GameStage::HandFinished)
        ++number;
    drawTextCentered(painter, QRect(45, 208, 235, 27), QString("HAND  %1").arg(number), 14, gold, true);
    drawTextCentered(painter, QRect(45, 237, 235, 30), stages[static_cast<int>(engine_->getStage())], 16, Qt::white, true);
    int blind = engine_->getCurrentBigBlind();
    drawTextCentered(painter, QRect(720, 208, 235, 27), "BLINDS", 14, gold, true);
    drawTextCentered(painter, QRect(720, 237, 235, 30), QString("%1 / %2").arg(blind / 2).arg(blind), 17, Qt::white, true);

    int pot = engine_->getPotManager().getTotalPot();
    drawTextCentered(painter, QRect(295, 166, 410, 34), QString("Pot  %1").arg(pot), 23, Qt::white, true);
    for (int i = 0; i < PokerConstants::BOARD_CARDS; ++i) {
        int x = 315 + 76 * i;
        if (i < board.size())
            drawCard(painter, x, 207, 66, board[i], false);
        else {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(Qt::lightGray);
            painter.drawRect(x, 207, 66, 90);
        }
    }
    for (int i = 0; i < table.getPlayerCount(); ++i)
        drawPlayer(painter, i);
}

//Панель действий

ActionPanel::ActionPanel(QWidget* parent) : QWidget(parent) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* values = new QHBoxLayout;
    betSlider_ = new QSlider(Qt::Horizontal);
    betSpinBox_ = new QSpinBox;
    betSpinBox_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    betSpinBox_->setMinimumWidth(118);
    timerBar_ = new QProgressBar;
    timerBar_->setAlignment(Qt::AlignCenter);
    values->addWidget(new QLabel("Bet to"));
    values->addWidget(betSlider_, 3);
    values->addWidget(betSpinBox_);
    values->addSpacing(20);
    values->addWidget(timerBar_, 2);
    layout->addLayout(values);
    //двигаем ползунок - меняется число, вводим число - двигается ползунок
    connect(betSlider_, &QSlider::valueChanged, betSpinBox_, &QSpinBox::setValue);
    connect(betSpinBox_, &QSpinBox::valueChanged, betSlider_, &QSlider::setValue);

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
    betSlider_->setEnabled(canBet);
    betSpinBox_->setEnabled(canBet);
    //ставка за весь круг с учётом уже поставленных фишек
    int minimum = 0;
    int maximum = 0;
    if (canBet) {
        minimum = legal.getMinRaiseTo();
        maximum = legal.getMaxRaiseTo();
    }
    betSlider_->setRange(minimum, maximum);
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

void ActionPanel::setRemainingTime(int remaining, int total) {
    timerBar_->setRange(0, total);
    timerBar_->setValue(remaining);
    if (remaining > 0)
        timerBar_->setFormat("Your turn  ·  %v s");
    else
        timerBar_->setFormat("Waiting");
}

//Главное окно

MainWindow::MainWindow() {
    setWindowTitle("Texas Hold’em");
    resize(960, 660);
    //в одном окне переключаем меню и игру
    stackedWidget_ = new QStackedWidget(this);
    setCentralWidget(stackedWidget_);

    mainMenu_ = new QWidget;
    QVBoxLayout* menu = new QVBoxLayout(mainMenu_);
    menu->setSpacing(15);
    QLabel* title = new QLabel("<h1>Texas Hold’em</h1>");
    QPushButton* start = new QPushButton("New tournament");
    QPushButton* quit = new QPushButton("Exit");
    start->setFixedSize(200, 36);
    quit->setFixedSize(200, 36);
    menu->addStretch();
    menu->addWidget(title, 0, Qt::AlignCenter);

    menu->addWidget(start, 0, Qt::AlignCenter);
    menu->addWidget(quit, 0, Qt::AlignCenter);
    menu->addStretch();

    gamePage_ = new QWidget;
    QVBoxLayout* game = new QVBoxLayout(gamePage_);
    QHBoxLayout* header = new QHBoxLayout;
    QLabel* logo = new QLabel("Texas Hold’em");
    message_ = new QLabel;
    message_->setAlignment(Qt::AlignCenter);
    message_->setWordWrap(true);
    message_->setTextFormat(Qt::PlainText);
    QPushButton* pause = new QPushButton("Pause");
    header->addWidget(logo);
    header->addWidget(message_, 1);
    header->addWidget(pause);
    tableWidget_ = new TableWidget;
    actionPanel_ = new ActionPanel;
    game->addLayout(header);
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
    while (!started && settings.exec() == QDialog::Accepted) {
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
    setMessage("Click a bot to change its strategy");
}

void MainWindow::setMessage(const QString& text) {
    message_->setText(text);
}

void MainWindow::showPauseMenu() {
    QMessageBox box(this);
    box.setWindowTitle("Pause");
    box.setText("Tournament paused");
    box.addButton("Resume", QMessageBox::RejectRole);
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
        scheduleTurn();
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
    QApplication::quit();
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
    panel->setRemainingTime(remainingTime_, engine_->getConfig().getTurnTime());
    window_->getTableWidget()->update();
}

//один таймер ждёт человека, второй запускает следующий шаг движка
void Presenter::scheduleTurn() {
    turnTimer_.stop();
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

//после распределения банка чоищаем карты и ставки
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
    updateView();
    bool out = table.getPlayer(0)->getStatus() == PlayerStatus::Eliminated;
    if (engine_->getStage() == GameStage::GameFinished) {
        window_->showGameOver(!out);
        endGame();
    }
    else if (out && !eliminationShown_) {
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
    window_->getActionPanel()->setRemainingTime(remainingTime_, engine_->getConfig().getTurnTime());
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
        window_->getTableWidget()->update();
    }
    catch (const Error& error) {
        handleError(error);
    }
}
