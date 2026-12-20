#include "GameEngine.hpp"

GameConfig::GameConfig() 
    : botCount_(1), initialChips_(1000), initialBigBlind_(20), 
        blindIncreaseInterval_(10), turnTime_(20),
        seed_(0)
{}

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

GameTable::GameTable()
    : players_{}, deck_{}, communityCards_{}, dealerIndex_(-1)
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


void GameTable::prepareHand(RandomGenerator& rng) {
    int playerCount = getPlayerCount();
    int activePlayers = 0;
    for (int i = 0; i < playerCount; ++i) {
        if (players_[i]->getStatus() != PlayerStatus::Eliminated) 
            ++activePlayers;
    }
    if (activePlayers < 2)
        throw InvalidStateError("Need at least 2 non-eliminated players to prepare a hand");
    
    communityCards_.clear();
    deck_.reset() ;
    deck_.shuffle(rng); 
    
    dealerIndex_ = getNextNonEliminatedIndex(dealerIndex_);

    for (int i=0; i < playerCount; ++i) 
        players_[i] -> prepareHand();

    for (int c = 0; c < static_cast<int>(PokerConstants::POCKET_CARDS); ++c) {
        int idx = getNextNonEliminatedIndex(dealerIndex_);
        for (int i = 0; i < activePlayers; ++i) {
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

BettingRound::BettingRound(GameTable& table) 
    : table_(table), currentPlayerIndex_(-1), currentBet_(0), minRaise_(0),
        lastActedBet_{}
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
    int playerCount = table_.getPlayerCount();
    int activeCount = 0;
    int inHandCount = 0;
    bool allActiveSettled = true;

    for (int i = 0; i < playerCount; ++i) {
        const Player* player = table_.getPlayer(i);
        if (player->getStatus() == PlayerStatus::Active || player->getStatus() == PlayerStatus::AllIn)
            ++inHandCount;
        if (player->getStatus() == PlayerStatus::Active) {
            ++activeCount;
            if (lastActedBet_[i] == -1 || player->getRoundBet() != currentBet_)
                allActiveSettled = false; 
        }
    }

    return (inHandCount <=1) || (activeCount == 0) || allActiveSettled;
}



