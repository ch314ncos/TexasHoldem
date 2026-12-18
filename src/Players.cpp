// #include "Utils.hpp"
#include "Players.hpp"

// ... Sasha's part ...

// ----------------------------- Player -----------------------------

Action::Action(ActionType type, int amount)
    : type_(type), amount_(amount)
{}

ActionType Action::getType() const { return type_; }
int Action::getAmount() const { return amount_; }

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

int LegalActions::getCallAmount() const { return callAmount_; }
int LegalActions::getMinRaiseTo() const { return minRaiseTo_; }
int LegalActions::getMaxRaiseTo() const { return maxRaiseTo_; }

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
    snprintf(name_, sizeof(name_), "%s", name);
}

int Player::getId() const { return id_; }
const char* Player::getName() const { return name_; }
int Player::getChips() const { return chips_; }
int Player::getRoundBet() const { return roundBet_; }
int Player::getTotalBet() const { return totalBet_; }
PlayerStatus Player::getStatus() const { return status_; }
const Array<Card, 2>& Player::getPocketCards() const { return pocketCards_; }

void Player::prepareHand() {
    if (status_ != PlayerStatus::Eliminated)
        status_ = PlayerStatus::Active;
    roundBet_ = 0;
    totalBet_ = 0;
    pocketCards_.clear();
}

void Player::receiveCard(const Card& card) { pocketCards_.pushBack(card); }
void Player::commitChips(int amount) {
    if (amount <= 0 || amount > chips_) 
        throw InvalidStateError("Invalid chip commit amount");
    chips_ -= amount;
    roundBet_ += amount;
    totalBet_ += amount;
    if (chips_ == 0) 
        status_ = PlayerStatus::AllIn;
}
void Player::resetRoundBet() { roundBet_ = 0; }
void Player::fold() { status_ = PlayerStatus::Folded; }

void Player::settleHand(int payout) {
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
    if (pendingAction_.getType() != ActionType::None) {
        throw InvalidStateError("Pending action already exists");
    }
    pendingAction_ = action;
}

Action HumanPlayer::step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) {
    if (pendingAction_.getType() == ActionType::None) {
        throw InvalidStateError("No pending action submitted");
    }
    Action action = pendingAction_;
    pendingAction_ = Action(ActionType::None, 0);
    return action;
}

BotPlayer::BotPlayer(int id, const char* name, int chips, BotStrategy* strategy)
    : Player(id, name, chips), strategy_(strategy)
{}

BotPlayer::~BotPlayer() { delete strategy_; }

Action BotPlayer::step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) {
    return strategy_->decide(*this, table, legalActions, rng);
}

void BotPlayer::setStrategy(BotStrategy* strategy) {
    if (strategy_ != strategy) {
        delete strategy_;
        strategy_ = strategy;
    }
}

const char* BotPlayer::getStrategyName() const { return strategy_->getName(); }
