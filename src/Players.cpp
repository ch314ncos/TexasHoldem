// #include "Utils.hpp"
#include "Players.hpp"
#include "GameEngine.hpp"


// ... Sasha's part ...

// ----------------------------- Player -----------------------------

Action::Action()
    : type_(ActionType::None), amount_(0)
{}

Action::Action(ActionType type, int amount)
    : type_(type), amount_(amount)
{}

const char* Action::typeToString(ActionType type) {
    switch (type) {
        case ActionType::Fold:      return "Fold";
        case ActionType::Check:     return "Check";
        case ActionType::Call:      return "Call";
        case ActionType::Bet:       return "Bet";
        case ActionType::Raise:     return "Raise";
        case ActionType::AllIn:     return "AllIn";
        case ActionType::None:      return "None";
        default:                    return "Unknown";
    }
}

LegalActions::LegalActions() 
    : available_{}, callAmount_(0), minRaiseTo_(0), maxRaiseTo_(0)
{}

bool LegalActions::operator[](ActionType type) const {
    int idx = static_cast<int>(type);
    int size = static_cast<int>(ActionType::Count);
    if (idx >= size)
        throw IndexError(idx, size);

    return available_[idx];
}


Player::Player(int id, const char* name, int chips) 
    : id_(id), chips_(chips), roundBet_(0), totalBet_(0), status_(PlayerStatus::Active), pocketCards_{}
{
    if (chips < 0)
        throw InvalidStateError("Initial chips cannot be negative");
    if (name == nullptr) 
        throw InvalidStateError("Player name cannot be null");
    snprintf(name_, sizeof(name_), "%s", name);
}

void Player::prepareHand() {
    if (status_ != PlayerStatus::Eliminated)
        status_ = PlayerStatus::Active;
    roundBet_ = 0;
    totalBet_ = 0;
    pocketCards_.clear();
}

void Player::receiveCard(const Card& card) {
    if (status_ == PlayerStatus::Eliminated)
        throw InvalidStateError("Eliminated player cannot receive cards"); 
    pocketCards_.pushBack(card); 
}
void Player::commitChips(int amount) {
    if (status_ == PlayerStatus::Eliminated)
        throw InvalidStateError("Eliminated player cannot commit chips");
    if (amount <= 0 || amount > chips_) 
        throw InvalidStateError("Invalid chip commit amount");
    chips_ -= amount;
    roundBet_ += amount;
    totalBet_ += amount;
    if (chips_ == 0) 
        status_ = PlayerStatus::AllIn;
}
void Player::resetRoundBet() { roundBet_ = 0; }
void Player::fold() { 
    if (status_ == PlayerStatus::Eliminated)
        throw InvalidStateError("Eliminated player cannot fold");
    status_ = PlayerStatus::Folded; 
}

void Player::settleHand(int payout) {
    if (payout < 0)
        throw InvalidStateError("Payout cannot be negative");
    prepareHand();
    if (status_ != PlayerStatus::Eliminated) 
        chips_ += payout;
    if (chips_ == 0) 
        status_ = PlayerStatus::Eliminated;
}

HumanPlayer::HumanPlayer(int id, const char* name, int chips) 
    : Player(id, name, chips), pendingAction_(Action(ActionType::None, 0))
{}

void HumanPlayer::submitAction(const Action& action) {
    if (pendingAction_.getType() != ActionType::None) 
        throw InvalidStateError("Pending action already exists");
    pendingAction_ = action;
}

Action HumanPlayer::step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) {
    if (pendingAction_.getType() == ActionType::None) 
        throw InvalidStateError("No pending action submitted");
    Action action = pendingAction_;
    pendingAction_ = Action(ActionType::None, 0);
    return action;
}

BotPlayer::BotPlayer(int id, const char* name, int chips, BotStrategy* strategy)
    : Player(id, name, chips), strategy_(strategy)
{
    if (strategy_ == nullptr) 
        throw InvalidStateError("Bot strategy cannot be null");
}

BotPlayer::~BotPlayer() { delete strategy_; }

Action BotPlayer::step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) {
    return strategy_->decide(*this, table, legalActions, rng);
}

void BotPlayer::setStrategy(BotStrategy* strategy) {
    if (strategy_ == nullptr) 
        throw InvalidStateError("Bot strategy is null");
    if (strategy_ != strategy) {
        delete strategy_;
        strategy_ = strategy;
    }
}

const char* BotPlayer::getStrategyName() const { return strategy_->getName(); }


MonteCarloStrategy::MonteCarloStrategy(int simulationCount) 
    : BotStrategy(), simulationCount_(simulationCount)
{
    if (simulationCount_ <= 0) 
        throw InvalidStateError("Simulation count must be positive");
}

Action MonteCarloStrategy::decide(const Player& player, 
    const GameTable& table, const LegalActions& legalActions, 
    RandomGenerator& rng) 
{
    const Array<Card, PokerConstants::POCKET_CARDS> myCards = player.getPocketCards();
    const Array<Card, PokerConstants::BOARD_CARDS> community = table.getCommunityCards();   

    // count active or allin
    int opponents = 0;
    int playerCount = table.getPlayerCount();
    for (int i=0; i < playerCount; ++i) {
        const Player* p = table.getPlayer(i);
        if (p->getId() != player.getId()  && 
            (p->getStatus() == PlayerStatus::Active || p->getStatus() == PlayerStatus::AllIn))
            ++opponents;  
    }
    
    // strange situation, we have to win immediately, so my be do all in, so all will comeback anyway
    if (opponents == 0) {
        if (legalActions[ActionType::Check]) 
            return Action(ActionType::Check, 0);
        if (legalActions[ActionType::Call])  
            return Action(ActionType::Call, legalActions.getCallAmount());
        return Action(ActionType::Fold, 0);
    }

    // build deck excluding myCards
    Array<Card, PokerConstants::DECK_SIZE> baseCards;
    for (int s = static_cast<int>(Suit::Clubs); s < PokerConstants::SUIT_COUNT; ++s) {
        for (int r = PokerConstants::MIN_RANK; r <= PokerConstants::MAX_RANK; ++r) {
            Card c = {static_cast<Suit>(s), static_cast<Rank>(r)};
            bool used = false;

            for (int i = 0; i < myCards.size() && !used; ++i) 
                used = (myCards[i] == c);
            for (int i = 0; i < community.size() && !used; ++i) 
                used = (community[i] == c);
            

            if (!used) baseCards.pushBack(c);
        } 
    }

    Deck baseDeck(baseCards);
    HandEvaluator evaluator;

    // simulations
    double score = 0.0;
    int missingCommunity = PokerConstants::BOARD_CARDS - community.size();

    for (int sim = 0; sim < simulationCount_; ++sim) {
        Deck simDeck = baseDeck;
        simDeck.shuffle(rng);
  
        Array<Card, PokerConstants::BOARD_CARDS> fullBoard = community;
        for (int i = 0; i < missingCommunity; ++i) 
            fullBoard.pushBack(simDeck.draw());
        
        HandRank myRank = evaluator.evaluate(myCards, fullBoard);

        bool lost = false;
        int ties = 0;
        
        for (int opp = 0; opp < opponents && !lost; ++opp) {
            Array<Card, 2> oppCards;
            oppCards.pushBack(simDeck.draw());
            oppCards.pushBack(simDeck.draw());

            HandRank oppRank = evaluator.evaluate(oppCards, fullBoard);
            if (oppRank > myRank) 
                lost = true;
            else if (oppRank == myRank) 
                ++ties;
        }

        if (!lost) 
            score += 1.0 / (ties + 1);
    }

    double equity = score / simulationCount_;
    int callAmount = legalActions.getCallAmount();

    Action a;

    double equity_aggr_threshold = 0.7;
    double equity_tight_threshold = 0.4;

    if (equity >= equity_aggr_threshold) {
        if (legalActions[ActionType::Raise]) {
            int target = (legalActions.getMinRaiseTo() + legalActions.getMaxRaiseTo()) / 2;
            a = Action(ActionType::Raise, target);
        }
        else if (legalActions[ActionType::Bet]) 
            a = Action(ActionType::Bet, legalActions.getMinRaiseTo());
        else if (legalActions[ActionType::AllIn]) 
            a =  Action(ActionType::AllIn, player.getChips());
        else if (legalActions[ActionType::Call]) 
            a = Action(ActionType::Call, callAmount);
        else 
            a = Action(ActionType::Check, 0);
    }
    else if (equity >= equity_tight_threshold) {
        if (legalActions[ActionType::Check]) 
            a = Action(ActionType::Check, 0);
        else if (legalActions[ActionType::Call]) 
            a = Action(ActionType::Call, callAmount);
        else 
            a = Action(ActionType::Fold, 0);
    }
    else if (legalActions[ActionType::Check]) 
        a = Action(ActionType::Check, 0);
    else 
        a = Action(ActionType::Fold, 0);

    return a;
}

