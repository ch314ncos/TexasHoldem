#pragma once

#include "Utils.hpp"
#include "Players.hpp"

enum class GameStage {
    NotStarted,
    Preflop,
    Flop,
    Turn,
    River,
    Showdown,
    HandFinished,
    GameFinished
};

class GameConfig {
    int botCount_;
    int initialChips_;
    int initialBigBlind_;
    int blindIncreaseInterval_;
    int turnTime_;
    unsigned int seed_;

public:
    static constexpr int MIN_BOTS = 1;
    static constexpr int MAX_BOTS = 4;
    static constexpr int MAX_PLAYERS = MAX_BOTS + 1;

    explicit GameConfig();
    GameConfig(int botCount, int initialChips, int bigBlind,
               int blindIncreaseInterval, int turnTime,
               unsigned int seed);
    ~GameConfig() = default;

    GameConfig(const GameConfig&) = default;
    GameConfig& operator=(const GameConfig&) = default;

    int getBotCount() const { return botCount_; }
    int getInitialChips() const { return initialChips_; }
    int getInitialBigBlind() const { return initialBigBlind_; }
    int getBlindIncreaseInterval() const { return blindIncreaseInterval_; }
    int getTurnTime() const { return turnTime_; }
    unsigned int getSeed() const { return seed_; }
};

class GameTable {
    Array<Player*, GameConfig::MAX_PLAYERS> players_;
    Deck deck_;
    Array<Card, PokerConstants::BOARD_CARDS> communityCards_;
    int dealerIndex_;

public:
    explicit GameTable();
    ~GameTable();

    GameTable(const GameTable& other) = delete;
    GameTable& operator=(const GameTable& other) = delete;

    void addPlayer(Player* player);
    Player* getPlayer(int index);
    const Player* getPlayer(int index) const;
    int getNextPlayerIndex(int index) const;
    int getNextNonEliminatedIndex(int index) const;
    int getNextActivePlayerIndex(int index) const;

    int getPlayerCount() const { return players_.size(); }
    const Array<Card, PokerConstants::BOARD_CARDS>& getCommunityCards() const { return communityCards_; }
    int getDealerIndex() const { return dealerIndex_; }

    void prepareHand(RandomGenerator& rng);
    void dealCommunityCards(int cardCount);
    void clear();
};

class BettingRound {
    GameTable& table_;
    int currentPlayerIndex_;
    int currentBet_;
    int minRaise_;
    Array<int, GameConfig::MAX_PLAYERS> lastActedBet_;

public:
    explicit BettingRound(GameTable& table);
    ~BettingRound() = default;

    BettingRound(const BettingRound&) = delete;
    BettingRound& operator=(const BettingRound&) = delete;

    void start(int bigBlind, bool isPreflop);

    int getCurrentPlayerIndex() const { return currentPlayerIndex_; }
    int getCurrentBet() const { return currentBet_; }

    LegalActions getLegalActions() const;
    void applyAction(const Action& action);
    bool isFinished() const;
};
