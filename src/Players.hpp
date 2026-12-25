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
    int amount_;//сколько фишек

public:
    Action();
    Action(ActionType type, int amount);

    Action(const Action&) = default;
    Action& operator=(const Action&) = default;
    ~Action() = default;

    ActionType getType() const { return type_; }
    int getAmount() const { return amount_; }
    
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

    LegalActions(const LegalActions&) = default;
    LegalActions& operator=(const LegalActions&) = default;
    ~LegalActions() = default;

    int getCallAmount() const { return callAmount_; }
    int getMinRaiseTo() const { return minRaiseTo_; }
    int getMaxRaiseTo() const { return maxRaiseTo_; }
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
    Array<Card> pocketCards_;

public:
    Player(int id, const char* name, int chips);

    virtual ~Player() = default;
    Player(const Player& other) = delete;
    Player& operator=(const Player& other) = delete;

    virtual Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) = 0;

    int getId() const { return id_; }
    const char* getName() const { return name_; }
    int getChips() const { return chips_; }
    int getRoundBet() const { return roundBet_; }
    int getTotalBet() const { return totalBet_; }
    PlayerStatus getStatus() const { return status_; }
    const Array<Card>& getPocketCards() const { return pocketCards_; }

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
    HumanPlayer(const HumanPlayer& other) = delete;
    HumanPlayer& operator=(const HumanPlayer& other) = delete;

    void submitAction(const Action& action);
    Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) override;
};

class BotPlayer : public Player {
    BotStrategy* strategy_;

public:
    BotPlayer(int id, const char* name, int chips, BotStrategy* strategy);
    ~BotPlayer() override;
    BotPlayer(const BotPlayer& other) = delete;
    BotPlayer& operator=(const BotPlayer& other) = delete;
    
    Action step(const GameTable& table, const LegalActions& legalActions, RandomGenerator& rng) override;
    void setStrategy(BotStrategy* strategy);
    const char* getStrategyName() const;
};

// ------------------ Bot Strategies ----------------------

enum class StrategyType {
    RandomStrategy,
    TightStrategy,
    AggressiveStrategy,
    MonteCarloStrategy
};

class BotStrategy {
protected://чтобы было доступно самому классу и его наследникам но недоступно напрямую из внешнего кода
    BotStrategy() = default;
public:
    virtual ~BotStrategy() = default;
    BotStrategy(const BotStrategy&) = delete;
    BotStrategy& operator=(const BotStrategy&) = delete;

    virtual Action decide(const Player& player, const GameTable& table, 
            const LegalActions& legalActions, RandomGenerator& rng) = 0;
    virtual const char* getName() const = 0;
};

class MonteCarloStrategy : public BotStrategy {
    int simulationCount_;
public:
    MonteCarloStrategy(int simulationCount = 10000);
    MonteCarloStrategy(const MonteCarloStrategy&) = delete;
    MonteCarloStrategy& operator=(const MonteCarloStrategy&) = delete;

    Action decide(const Player& player, const GameTable& table, 
            const LegalActions& legalActions, RandomGenerator& rng) override;
    const char* getName() const override { return "MonteCarlo"; }
    ~MonteCarloStrategy() override = default;
};

// ... Misha's part ...

class RandomStrategy : public BotStrategy {
public:
    RandomStrategy() = default;
    RandomStrategy(const RandomStrategy&) = delete;
    RandomStrategy& operator=(const RandomStrategy&) = delete;

    Action decide(const Player& player, const GameTable& table, 
        const LegalActions& legalActions, RandomGenerator& rng) override;
    const char* getName() const override { return "Random"; }
    ~RandomStrategy() override = default;
};

class TightStrategy : public BotStrategy {
public:
    TightStrategy() = default;
    TightStrategy(const TightStrategy&) = delete;
    TightStrategy& operator=(const TightStrategy&) = delete;

    Action decide(const Player& player, const GameTable& table,
        const LegalActions& legalActions, RandomGenerator& rng) override;
    const char* getName() const override { return "Tight"; }
    ~TightStrategy() override = default;
};

class AggressiveStrategy : public BotStrategy {
public:
    AggressiveStrategy() = default;
    AggressiveStrategy(const AggressiveStrategy&) = delete;
    AggressiveStrategy& operator=(const AggressiveStrategy&) = delete;

    Action decide(const Player& player, const GameTable& table,
        const LegalActions& legalActions, RandomGenerator& rng) override;
    const char* getName() const override { return "Aggressive"; }
    ~AggressiveStrategy() override = default;
};