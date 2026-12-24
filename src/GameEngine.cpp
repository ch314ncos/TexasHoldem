#include "GameEngine.hpp"
#include <algorithm>

//  ------------ GameConfig ------------

GameConfig::GameConfig() 
    : botCount_(1), initialChips_(1000), initialBigBlind_(20), 
        blindIncreaseInterval_(10), turnTime_(20),
        seed_(0)
{}

const int GameConfig::MIN_BOTS;
const int GameConfig::MAX_BOTS;
const int GameConfig::MAX_PLAYERS;

GameConfig::GameConfig(int botCount, int initialChips, int bigBlind,
               int blindIncreaseInterval, int turnTime,
               unsigned int seed)
    : botCount_(botCount), initialChips_(initialChips), initialBigBlind_(bigBlind),
        blindIncreaseInterval_(blindIncreaseInterval), turnTime_(turnTime),
        seed_(seed)
{
    if (botCount < MIN_BOTS || botCount > MAX_BOTS)
        throw ConfigurationError("Number of bots is out of limits");
    if (initialChips <= 0)
        throw ConfigurationError("Initial chips must be positive");
    if (bigBlind <= 0)
        throw ConfigurationError("Big blind must be positive");
    if (bigBlind > initialChips)
        throw ConfigurationError("Big blind cannot exceed initial chips");
    if (blindIncreaseInterval < 0)
        throw ConfigurationError("Blind increase interval cannot be negative");
    if (turnTime <= 0)
        throw ConfigurationError("Turn time must be positive");
}

// ------------ GameTable --------------

GameTable::GameTable()
    : players_(GameConfig::MAX_PLAYERS), deck_{},
      communityCards_(PokerConstants::BOARD_CARDS),
      dealerIndex_(-1)
{}

GameTable::~GameTable() { clear(); }

void GameTable::addPlayer(Player* player) {
    if (!player)
        throw InvalidStateError("Cannot add null player to table");
    players_.pushBack(player); 
}

Player* GameTable::getPlayer(int index) { return players_[index]; }
const Player* GameTable::getPlayer(int index) const { return players_[index]; }

int GameTable::getNextPlayerIndex(int index) const {
    int playerCount = getPlayerCount();
    return playerCount == 0 ? -1 : (index + 1) % playerCount;
}

int GameTable::getNextNonEliminatedIndex(int index) const {
    int count = getPlayerCount();
    int nextIndex = -1;
    if (count > 0) {
        int start = getNextPlayerIndex(index);
        int idx = start;
        do {
            if (players_[idx]->getStatus() != PlayerStatus::Eliminated)
                nextIndex = idx; 
            else
                idx = getNextPlayerIndex(idx);
        } while (nextIndex == -1 && idx != start);
    }
    return nextIndex;
}

int GameTable::getNextActivePlayerIndex(int index) const {
    int count = getPlayerCount();
    int nextIndex = -1;
    if (count > 0) {
        int start = getNextPlayerIndex(index);
        int idx = start;
        do {
            if (players_[idx]->getStatus() == PlayerStatus::Active) 
                nextIndex = idx;
            else
                idx = getNextPlayerIndex(idx);
        } while (nextIndex == -1 && idx != start);
    }
    return nextIndex;
}

int GameTable::countNonEliminatedPlayers() const {
    int count = 0;
    int playerCount = getPlayerCount();
    for (int i = 0; i < playerCount; ++i) {
        if (players_[i]->getStatus() != PlayerStatus::Eliminated)
            ++count;
    }
    return count;
}

int GameTable::countActivePlayers() const {
    int count = 0;
    int playerCount = getPlayerCount();
    for (int i = 0; i < playerCount; ++i) {
        if (players_[i]->getStatus() == PlayerStatus::Active)
            ++count;
    }
    return count;
}

int GameTable::countInHandPlayers() const {
    int count = 0;
    int playerCount = getPlayerCount();
    for (int i = 0; i < playerCount; ++i) {
        PlayerStatus status = players_[i]->getStatus();
        if (status == PlayerStatus::Active || status == PlayerStatus::AllIn)
            ++count;
    }
    return count;
}


void GameTable::prepareHand(RandomGenerator& rng) {
    int playerCount = getPlayerCount();

    int nonEliminatedCount = countNonEliminatedPlayers();
    if (nonEliminatedCount < 2)
        throw InvalidStateError("Need at least 2 non-eliminated players to prepare a hand");
    
    communityCards_.clear();
    deck_.reset() ;
    deck_.shuffle(rng); 
    
    dealerIndex_ = getNextNonEliminatedIndex(dealerIndex_);

    for (int i=0; i < playerCount; ++i) 
        players_[i] -> prepareHand();

    for (int c = 0; c < static_cast<int>(PokerConstants::POCKET_CARDS); ++c) {
        int idx = getNextNonEliminatedIndex(dealerIndex_);
        for (int i = 0; i < nonEliminatedCount; ++i) {
            players_[idx]->receiveCard(deck_.draw());
            idx = getNextNonEliminatedIndex(idx);
        }
    }
}

void GameTable::dealCommunityCards(int cardCount) {
    if (cardCount <= 0) 
        throw InvalidStateError("Number of community cards to deal must be positive");
    if (communityCards_.size() + cardCount > PokerConstants::BOARD_CARDS)
        throw InvalidStateError("Cannot deal more than 5 community cards");

    deck_.burn();
    for (int i = 0; i < cardCount; ++i) 
        communityCards_.pushBack(deck_.draw());
}

void GameTable::clear() {
    for (int i = 0; i < getPlayerCount(); ++i)
        delete players_[i];
    players_.clear();
    communityCards_.clear();
    deck_.reset();
    dealerIndex_ = -1;
}

// ---------------- BettingRound --------------

BettingRound::BettingRound(GameTable& table)
    : table_(table), currentPlayerIndex_(-1), currentBet_(0), minRaise_(0),
      lastActedBet_(GameConfig::MAX_PLAYERS)
{}

void BettingRound::start(int bigBlind, bool isPreflop) {
    int playerCount = table_.getPlayerCount();

    lastActedBet_.clear();
    for (int i = 0; i < playerCount; ++i) {
        lastActedBet_.pushBack(-1);
        table_.getPlayer(i)->resetRoundBet();
    }
    
    minRaise_ = bigBlind;

    if (isPreflop) {
        currentBet_ = bigBlind;
    
        int idx_sb = table_.getNextNonEliminatedIndex(table_.getDealerIndex());
        int idx_bb = table_.getNextNonEliminatedIndex(idx_sb);

        Player* pl_sb = table_.getPlayer(idx_sb);
        Player* pl_bb = table_.getPlayer(idx_bb);

        int sbAmount = std::min(bigBlind / 2, pl_sb->getChips());
        int bbAmount = std::min(bigBlind, pl_bb->getChips());

        pl_sb->commitChips(sbAmount);
        pl_bb->commitChips(bbAmount);
        
        currentPlayerIndex_ = idx_bb;
    }
    else {
        currentBet_ = 0;
        currentPlayerIndex_ = table_.getDealerIndex();
    }
    
    currentPlayerIndex_ = table_.getNextActivePlayerIndex(currentPlayerIndex_);
}

LegalActions BettingRound::getLegalActions() const {
    LegalActions legal;

    if (currentPlayerIndex_ != -1) {
        const Player* player = table_.getPlayer(currentPlayerIndex_);
        int chips = player->getChips();
        int roundBet = player->getRoundBet();
        int toCall = currentBet_ - roundBet;
        int maxRaiseTo = roundBet + chips;

        legal.callAmount_ = std::min(toCall, chips);
        legal.minRaiseTo_ = currentBet_ + minRaise_;
        legal.maxRaiseTo_ = maxRaiseTo;

        if (player->getStatus() == PlayerStatus::Active) {
            legal.available_[static_cast<int>(ActionType::Fold)] = true;

            if (toCall == 0) 
                legal.available_[static_cast<int>(ActionType::Check)] = true;
            else if (chips >= toCall)
                legal.available_[static_cast<int>(ActionType::Call)] = true;
            
            if (maxRaiseTo >= legal.minRaiseTo_) {
                if (currentBet_ == 0) 
                    legal.available_[static_cast<int>(ActionType::Bet)] = true;
                else 
                    legal.available_[static_cast<int>(ActionType::Raise)] = true;
            }

            legal.available_[static_cast<int>(ActionType::AllIn)] = true;
        }
    }

    return legal;
}

void BettingRound::applyAction(const Action& action) {
    if (currentPlayerIndex_ == -1) 
        throw InvalidStateError("No active player to apply action");
    
    Player* player = table_.getPlayer(currentPlayerIndex_);
    int playerId = player->getId();
    ActionType type = action.getType();
    int amount = action.getAmount();
    LegalActions legal = getLegalActions();

    if (type == ActionType::None || !legal[type]) 
        throw InvalidActionError(playerId, Action::typeToString(type), "Action is not legal");
    
    switch (type) {
        case ActionType::Fold:
            player->fold();
            lastActedBet_[currentPlayerIndex_] = player->getRoundBet();
            break;
        case ActionType::Check:
            lastActedBet_[currentPlayerIndex_] = currentBet_;
            break;
        case ActionType::Call:
            player->commitChips(legal.getCallAmount());
            lastActedBet_[currentPlayerIndex_] = currentBet_;
            break;
        case ActionType::Bet:
        case ActionType::Raise: {
            if (amount < legal.getMinRaiseTo() || amount > legal.getMaxRaiseTo()) 
                throw InvalidBetError(playerId, Action::typeToString(type), amount, "Bet/Raise amount out of bounds");
            int raiseDelta = amount - currentBet_;
            int chipsToCommit = amount - player->getRoundBet();
            player->commitChips(chipsToCommit);
            currentBet_ = amount;
            if (raiseDelta > minRaise_)
                minRaise_ = raiseDelta;
            lastActedBet_[currentPlayerIndex_] = currentBet_;
            break;
        }
        case ActionType::AllIn: {
            int chipsToCommit = player->getChips();
            int newRoundBet = player->getRoundBet() + chipsToCommit;
            player->commitChips(chipsToCommit);
            if (newRoundBet > currentBet_) {
                int raiseDelta = newRoundBet - currentBet_;
                if (raiseDelta >= minRaise_) 
                    minRaise_ = raiseDelta;
                currentBet_ = newRoundBet;
            }
            lastActedBet_[currentPlayerIndex_] = currentBet_;
            break;
        }
        default:
            throw InvalidActionError(playerId, Action::typeToString(type), "Unsupported action type");
    }  

    currentPlayerIndex_ = table_.getNextActivePlayerIndex(currentPlayerIndex_);
}

bool BettingRound::isFinished() const {
    int inHandCount = table_.countInHandPlayers();
    int activeCount = table_.countActivePlayers();
    bool allActiveSettled = true;

    if (inHandCount > 1 && activeCount > 0) {
        int playerCount = table_.getPlayerCount();
        for (int i = 0; i < playerCount; ++i) {
            const Player* player = table_.getPlayer(i);
            if (player->getStatus() == PlayerStatus::Active) {
                if (lastActedBet_[i] == -1 || player->getRoundBet() != currentBet_)
                    allActiveSettled = false;
            }
        }
    }

    return (inHandCount <=1) || (activeCount == 0) || allActiveSettled;
}

// -------------------- PotManager ------------------

PotManager::PotManager(GameTable& table, const HandEvaluator& evaluator)
    : table_(table), evaluator_(evaluator)
{}

int PotManager::getTotalPot() const { // collect form each
    int total = 0;
    int playerCount = table_.getPlayerCount();
    for (int i = 0; i < playerCount; ++i)
        total += table_.getPlayer(i)->getTotalBet();
    return total;
}

void PotManager::distributePots() {
    int playerCount = table_.getPlayerCount();
    
    if (playerCount == 0) {
        throw InvalidStateError("Cannot distribute pots with no players at table");
    }

    int inHandCount = 0;
    int lastInHandIdx = -1;
    for (int i = 0; i < playerCount; ++i) {
        PlayerStatus status = table_.getPlayer(i)->getStatus();
        if (status == PlayerStatus::Active || status == PlayerStatus::AllIn) {
            ++inHandCount;
            lastInHandIdx = i;
        }
    }

    if (inHandCount == 0)
        throw InvalidStateError("Cannot distribute pots with no players in hand");
    else if (inHandCount == 1) {
        int totalPot = getTotalPot();
        for (int i = 0; i < playerCount; ++i)
            table_.getPlayer(i)->settleHand(i == lastInHandIdx ? totalPot : 0);
    }
    else { // showdown setup
        Array<int> remaining(GameConfig::MAX_PLAYERS); // amount chips left
        Array<int> winnings(GameConfig::MAX_PLAYERS); // amount chips to win by each player 
        Array<bool> eligible(GameConfig::MAX_PLAYERS); // can each player win money (allin/active) begin with main pot
        Array<HandRank> hands(GameConfig::MAX_PLAYERS); // each player hand rank

        const Array<Card>& board = table_.getCommunityCards();

        // evaluate each player hand
        Array<Card> sevenCards(PokerConstants::SEVEN_CARD_COUNT);
        for (int i = 0; i < playerCount; ++i) {
            const Player* p = table_.getPlayer(i);
            remaining.pushBack(p->getTotalBet());
            winnings.pushBack(0);

            bool isEligible = (p->getStatus() == PlayerStatus::Active || p->getStatus() == PlayerStatus::AllIn);
            eligible.pushBack(isEligible);

            if (isEligible) {
                sevenCards.clear();
                const Array<Card>& pocket = p->getPocketCards();
                for (int c = 0; c < PokerConstants::POCKET_CARDS; ++c)
                    sevenCards.pushBack(pocket[c]);
                for (int c = 0; c < PokerConstants::BOARD_CARDS; ++c)
                    sevenCards.pushBack(board[c]);
                hands.pushBack(evaluator_.evaluateBest(sevenCards));
            }
            else hands.pushBack(HandRank{});
        }

        // handling main/side pots
        Array<int> winners(GameConfig::MAX_PLAYERS);
        Array<bool> contenders(GameConfig::MAX_PLAYERS);
        bool hasMoreLayers = true;
        
        while (hasMoreLayers) {
            int minBet = -1;
            for (int i = 0; i < playerCount; ++i) {
                if (eligible[i] && remaining[i] > 0) {
                    if (minBet == -1 || remaining[i] < minBet)
                        minBet = remaining[i];
                }
            }

            if (minBet == -1) 
                hasMoreLayers = false;
            else { 
                int potAmount = 0;
                // contenders to win this pot - main/side
                contenders.clear();
                for (int i = 0; i < playerCount; ++i) {
                    int contribution = std::min(remaining[i], minBet); // cap at remaining so folede or eliminated have less than MinBet
                    bool inThisPot = eligible[i] && (remaining[i] >= minBet); // can (?) with this pot
                    contenders.pushBack(inThisPot);
                    remaining[i] -= contribution;
                    potAmount += contribution;
                }

                bool hasBest = false;
                HandRank bestHand{};
                for (int i = 0; i < playerCount; ++i) {
                    if (contenders[i]) {
                        if (!hasBest || hands[i] > bestHand) {
                            bestHand = hands[i];
                            hasBest = true;
                        }
                    }
                }

                // collect winners id to distubute potAmount
                winners.clear();
                int idx = table_.getNextPlayerIndex(table_.getDealerIndex());
                for (int step = 0; step < playerCount; ++step) {
                    if (contenders[idx] && hands[idx] == bestHand)
                        winners.pushBack(idx);
                    idx = table_.getNextPlayerIndex(idx);
                }

                int winnerCount = winners.size();
                if (winnerCount == 0) 
                    throw InvalidStateError("No eligible winner found for pot layer");
                int share = potAmount / winnerCount;
                int remainder = potAmount % winnerCount; 
                for (int w = 0; w < winnerCount; ++w)
                    winnings[winners[w]] += share + (w < remainder ? 1 : 0);
            }
        }

        // apply winnings
        for (int i = 0; i < playerCount; ++i)
            table_.getPlayer(i)->settleHand(winnings[i]);
        
    }
}

// --------------------- GameEngine -----------------------------

GameEngine::GameEngine(const GameConfig& config)
    : config_(config),
      rng_(config.getSeed()),
      table_{},
      evaluator_{},
      bettingRound_(table_),
      potManager_(table_, evaluator_),
      stage_(GameStage::NotStarted),
      currentBigBlind_(config.getInitialBigBlind()),
      completedHands_(0),
      paused_(false)
{}

void GameEngine::beginNextHand() {
    if (table_.countNonEliminatedPlayers() < 2) 
        stage_ = GameStage::GameFinished;
    else {
        int interval = config_.getBlindIncreaseInterval();
        if (interval > 0 && completedHands_ > 0 && (completedHands_ % interval == 0))
            currentBigBlind_ *= 2;

        table_.prepareHand(rng_);
        stage_ = GameStage::Preflop;
        bettingRound_.start(currentBigBlind_, true);
    }
}

void GameEngine::advanceToNextStage() {
    if (table_.countInHandPlayers() <= 1) 
        stage_ = GameStage::Showdown;
    else if (stage_ == GameStage::Preflop) {
        table_.dealCommunityCards(3);
        stage_ = GameStage::Flop;
        bettingRound_.start(currentBigBlind_, false);
    }
    else if (stage_ == GameStage::Flop) {
        table_.dealCommunityCards(1);
        stage_ = GameStage::Turn;
        bettingRound_.start(currentBigBlind_, false);
    }
    else if (stage_ == GameStage::Turn) {
        table_.dealCommunityCards(1);
        stage_ = GameStage::River;
        bettingRound_.start(currentBigBlind_, false);
    }
    else if (stage_ == GameStage::River) 
        stage_ = GameStage::Showdown;
    else 
        throw InvalidStateError("Cannot advance stage outside of a betting round");
}

void GameEngine::startGame() {
    if (stage_ != GameStage::NotStarted && stage_ != GameStage::GameFinished)
        throw InvalidStateError("Cannot start game while another game is in progress");

    table_.clear();
    completedHands_ = 0;
    currentBigBlind_ = config_.getInitialBigBlind();
    paused_ = false;

    int initialChips = config_.getInitialChips();
    table_.addPlayer(new HumanPlayer(0, "You", initialChips));
    char name[8];
    for (int i = 1; i <= config_.getBotCount(); ++i) {
        std::snprintf(name, sizeof(name), "Bot %d", i);
        table_.addPlayer(new BotPlayer(i, name, initialChips, new RandomStrategy()));
    }

    beginNextHand();
}

Action GameEngine::makeStep() {
    Action result{};

    if (!paused_) {
        if (stage_ == GameStage::Preflop || stage_ == GameStage::Flop ||
            stage_ == GameStage::Turn || stage_ == GameStage::River) {
            if (bettingRound_.isFinished())
                advanceToNextStage();
            else {
                int idx = bettingRound_.getCurrentPlayerIndex();
                Player* current = table_.getPlayer(idx);
                if (current == nullptr) 
                    throw InvalidStateError("Current player pointer is null");
                result = current->step(table_, bettingRound_.getLegalActions(), rng_);
                if (result.getType() != ActionType::None) 
                    bettingRound_.applyAction(result);
            }
        }
        else if (stage_ == GameStage::Showdown) {
            potManager_.distributePots();
            ++completedHands_;
            stage_ = (table_.countNonEliminatedPlayers() < 2)
                         ? GameStage::GameFinished
                         : GameStage::HandFinished;
        }
        else if (stage_ == GameStage::HandFinished) 
            beginNextHand();
        else 
            throw InvalidStateError("Cannot step game in NotStarted or GameFinished stage");
    }

    // if ActionType::None, game waits for submitHumanAction() from GUI
    return result;
}

void GameEngine::submitHumanAction(const Action& action) {
    if (paused_)
        throw InvalidStateError("Cannot submit action while game is paused");

    if (stage_ != GameStage::Preflop && stage_ != GameStage::Flop &&
        stage_ != GameStage::Turn && stage_ != GameStage::River) 
        throw InvalidStateError("Cannot submit action outside of a betting stage");

    if (bettingRound_.isFinished()) 
        throw InvalidStateError("Cannot submit action after betting round has finished");

    int idx = bettingRound_.getCurrentPlayerIndex();
    HumanPlayer* human = dynamic_cast<HumanPlayer*>(table_.getPlayer(idx));
    if (human == nullptr) 
        throw InvalidStateError("It is not the human player's turn");

    human->submitAction(action);
}

void GameEngine::setBotStrategy(int playerIndex, StrategyType type) {
    int playerCount = table_.getPlayerCount();
    if (playerIndex < 0 || playerIndex >= playerCount) 
        throw IndexError(playerIndex, playerCount);

    BotPlayer* bot = dynamic_cast<BotPlayer*>(table_.getPlayer(playerIndex));
    if (bot == nullptr)
        throw InvalidStateError("Cannot set strategy for a non-bot player");

    BotStrategy* newStrategy = nullptr;
    if (type == StrategyType::RandomStrategy)
        newStrategy = new RandomStrategy();
    else if (type == StrategyType::TightStrategy)
        newStrategy = new TightStrategy();
    else if (type == StrategyType::AggressiveStrategy)
        newStrategy = new AggressiveStrategy();
    else if (type == StrategyType::MonteCarloStrategy) 
        newStrategy = new MonteCarloStrategy();
    else 
        throw InvalidStateError("Unknown bot strategy type");

    bot->setStrategy(newStrategy);
}

void GameEngine::pauseGame() { paused_ = true; }
void GameEngine::resumeGame() { paused_ = false; }
