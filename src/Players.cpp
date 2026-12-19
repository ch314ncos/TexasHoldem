// #include "Utils.hpp"
#include "Players.hpp"

// ... Sasha's part ...

// ----------------------------- Player -----------------------------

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
