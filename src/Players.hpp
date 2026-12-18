#pragma once

#include "Utils.hpp"


// ... Sasha's part ...

// Declaration of classes needed in Player block before their future definition 
class GameTable;
class BotStrategy;
class BettingRound;

// --------------------------- Player --------------------------

enum class ActionType {
    Fold,
    Check, 
    Call, 
    Bet, 
    Raise, 
    AllIn,
    Count,
    None
};

class Action {
    ActionType type_;
    int amount_;

public:
    Action(ActionType type, int amount);
    Action(const Action&) = default;
    Action& operator=(const Action&) = default;

    ActionType getType() const;
    int getAmount() const; 
    
    static const char* typeToString(ActionType type);
};

class LegalActions {
    bool available_[static_cast<int>(ActionType::Count)];
    int callAmount_; 
    int minRaiseTo_; 
    int maxRaiseTo_; 

    friend class BettingRound;

public:
    LegalActions();
    int getCallAmount() const;
    int getMinRaiseTo() const;
    int getMaxRaiseTo() const;
    bool operator[](ActionType type) const;
};

enum class PlayerStatus {
    Active,
    Folded,
    AllIn,
    Eliminated
};

class Player {
    int id_;
    char name_[32];
    int chips_;
    int roundBet_;
    int totalBet_;
    PlayerStatus status_;
    Array<Card, 2> pocketCards_;

public:
    Player(int id, const char* name, int chips);

    virtual ~Player() = default;
    Player(const Player& other) = delete;
    Player& operator=(const Player& other) = delete;

    virtual Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) = 0;

    int getId() const;
    const char* getName() const;
    int getChips() const;
    int getRoundBet() const;
    int getTotalBet() const;
    PlayerStatus getStatus() const;
    const Array<Card, 2>& getPocketCards() const;

    void prepareHand();
    void receiveCard(const Card& card);
    void commitChips(int amount);
    void resetRoundBet();
    void fold();
    void settleHand(int payout);
};

class HumanPlayer : public Player {
    Action pendingAction_;

public:
    HumanPlayer(int id, const char* name, int chips);
    ~HumanPlayer() override = default;
    void submitAction(const Action& action);
    Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) override;
};

class BotPlayer : public Player {
    BotStrategy* strategy_;

public:
    BotPlayer(int id, const char* name, int chips, BotStrategy* strategy);
    ~BotPlayer() override;
    Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) override;
    void setStrategy(BotStrategy* strategy);
    const char* getStrategyName() const;
};


// ... Misha's part ...

