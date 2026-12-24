#include "GameTester.hpp"
#include <cstring>

GameTester::GameTester()
    : passedTests_(0),
      failedTests_(0),
      failureMessages_{}
{}

void GameTester::check(bool condition, const char* message) {
    if (condition) 
        ++passedTests_;
    else {
        ++failedTests_;
        if (!failureMessages_.full()) {
            Array<char, 256> msg;
            if (message != nullptr) {
                for (int i = 0; i < 255 && message[i] != '\0'; ++i) 
                    msg.pushBack(message[i]);
            }
            msg.pushBack('\0');
            failureMessages_.pushBack(msg);
        }
    }
}

void GameTester::testArray() {
    Array<int, 3> arr;

    // 1. Initial state
    check(arr.size() == 0, "Array: initial size should be 0");
    check(!arr.full(), "Array: initial array should not be full");

    // 2. pushBack & operator[] (non-const)
    arr.pushBack(10);
    arr.pushBack(20);
    arr.pushBack(30);
    check(arr.size() == 3, "Array: size should be 3 after 3 pushBacks");
    check(arr.full(), "Array: should be full at capacity 3");
    check(arr[0] == 10 && arr[1] == 20 && arr[2] == 30, "Array: operator[] values mismatch");

    // 3. operator[] (const)
    const Array<int, 3>& constArr = arr;
    check(constArr[1] == 20, "Array: const operator[] value mismatch");

    // 4. CapacityError on pushBack when full
    bool caughtCapacity = false;
    try {
        arr.pushBack(40);
    } catch (const CapacityError& e) {
        caughtCapacity = (e.getCapacity() == 3);
    }
    check(caughtCapacity, "Array: pushBack on full array must throw CapacityError(3)");

    // 5. IndexError on operator[] out of bounds (negative and >= size)
    bool caughtNegIndex = false;
    try {
        arr[-1];
    } catch (const IndexError& e) {
        caughtNegIndex = (e.getIndex() == -1 && e.getSize() == 3);
    }
    check(caughtNegIndex, "Array: operator[-1] must throw IndexError(-1, 3)");

    bool caughtHighIndex = false;
    try {
        constArr[3];
    } catch (const IndexError& e) {
        caughtHighIndex = (e.getIndex() == 3 && e.getSize() == 3);
    }
    check(caughtHighIndex, "Array: const operator[3] must throw IndexError(3, 3)");

    // 6. popBack & clear
    arr.popBack();
    check(arr.size() == 2 && !arr.full(), "Array: popBack should decrement size and unset full");
    arr.clear();
    check(arr.size() == 0, "Array: clear should reset size to 0");

    // 7. ContainerError on popBack when empty
    bool caughtEmptyPop = false;
    try {
        arr.popBack();
    } catch (const ContainerError&) {
        caughtEmptyPop = true;
    }
    check(caughtEmptyPop, "Array: popBack on empty array must throw ContainerError");
}

void GameTester::testGameConfig() {
    // 1. Default constructor
    GameConfig def;
    check(def.getBotCount() == 1, "GameConfig: default botCount should be 1");
    check(def.getInitialChips() == 1000, "GameConfig: default initialChips should be 1000");
    check(def.getInitialBigBlind() == 20, "GameConfig: default initialBigBlind should be 20");
    check(def.getBlindIncreaseInterval() == 10, "GameConfig: default blindIncreaseInterval should be 10");
    check(def.getTurnTime() == 20, "GameConfig: default turnTime should be 20");
    check(def.getSeed() == 0, "GameConfig: default seed should be 0");

    // 2. Valid parameterized constructor (including boundary values)
    GameConfig valid(4, 500, 500, 0, 15, 42);
    check(valid.getBotCount() == 4, "GameConfig: valid botCount mismatch");
    check(valid.getInitialChips() == 500, "GameConfig: valid initialChips mismatch");
    check(valid.getInitialBigBlind() == 500, "GameConfig: valid bigBlind mismatch");
    check(valid.getBlindIncreaseInterval() == 0, "GameConfig: blindIncreaseInterval 0 should be allowed");
    check(valid.getTurnTime() == 15, "GameConfig: valid turnTime mismatch");
    check(valid.getSeed() == 42, "GameConfig: valid seed mismatch");

    // 3. Invalid botCount (below MIN_BOTS and above MAX_BOTS)
    bool caughtLowBots = false;
    try {
        GameConfig bad(GameConfig::MIN_BOTS - 1, 1000, 20, 10, 20, 0);
    } catch (const ConfigurationError&) {
        caughtLowBots = true;
    }
    check(caughtLowBots, "GameConfig: botCount < MIN_BOTS must throw ConfigurationError");

    bool caughtHighBots = false;
    try {
        GameConfig bad(GameConfig::MAX_BOTS + 1, 1000, 20, 10, 20, 0);
    } catch (const ConfigurationError&) {
        caughtHighBots = true;
    }
    check(caughtHighBots, "GameConfig: botCount > MAX_BOTS must throw ConfigurationError");

    // 4. Invalid initialChips (<= 0)
    bool caughtChips = false;
    try {
        GameConfig bad(1, 0, 20, 10, 20, 0);
    } catch (const ConfigurationError&) {
        caughtChips = true;
    }
    check(caughtChips, "GameConfig: initialChips <= 0 must throw ConfigurationError");

    // 5. Invalid bigBlind (<= 0 and > initialChips)
    bool caughtZeroBB = false;
    try {
        GameConfig bad(1, 1000, 0, 10, 20, 0);
    } catch (const ConfigurationError&) {
        caughtZeroBB = true;
    }
    check(caughtZeroBB, "GameConfig: bigBlind <= 0 must throw ConfigurationError");

    bool caughtHighBB = false;
    try {
        GameConfig bad(1, 1000, 1001, 10, 20, 0);
    } catch (const ConfigurationError&) {
        caughtHighBB = true;
    }
    check(caughtHighBB, "GameConfig: bigBlind > initialChips must throw ConfigurationError");

    // 6. Invalid blindIncreaseInterval (< 0)
    bool caughtInterval = false;
    try {
        GameConfig bad(1, 1000, 20, -1, 20, 0);
    } catch (const ConfigurationError&) {
        caughtInterval = true;
    }
    check(caughtInterval, "GameConfig: blindIncreaseInterval < 0 must throw ConfigurationError");

    // 7. Invalid turnTime (<= 0)
    bool caughtTurnTime = false;
    try {
        GameConfig bad(1, 1000, 20, 10, 0, 0);
    } catch (const ConfigurationError&) {
        caughtTurnTime = true;
    }
    check(caughtTurnTime, "GameConfig: turnTime <= 0 must throw ConfigurationError");
}

void GameTester::testPlayer() {
    GameTable table;
    LegalActions legal;
    RandomGenerator rng(42);

    // 1. Action & typeToString
    Action defaultAction;
    check(defaultAction.getType() == ActionType::None && defaultAction.getAmount() == 0,
          "Action: default constructor should be None with amount 0");

    Action raiseAction(ActionType::Raise, 100);
    check(raiseAction.getType() == ActionType::Raise && raiseAction.getAmount() == 100,
          "Action: parameterized constructor mismatch");
    check(!strcmp(Action::typeToString(ActionType::Raise), "Raise"),
          "Action: typeToString(Raise) mismatch");

    // 2. LegalActions::operator[] out-of-bounds
    bool caughtLegalIdx = false;
    try {
        legal[ActionType::Count];
    } catch (const IndexError& e) {
        caughtLegalIdx = (e.getIndex() == static_cast<int>(ActionType::Count));
    }
    check(caughtLegalIdx, "LegalActions: operator[Count] must throw IndexError");

    // 3. Player constructor validation (negative chips, null name)
    bool caughtNegChips = false;
    try {
        HumanPlayer bad(1, "Bad", -10);
    } catch (const InvalidStateError&) {
        caughtNegChips = true;
    }
    check(caughtNegChips, "Player: negative initial chips must throw InvalidStateError");

    bool caughtNullName = false;
    try {
        HumanPlayer bad(1, nullptr, 100);
    } catch (const InvalidStateError&) {
        caughtNullName = true;
    }
    check(caughtNullName, "Player: null name must throw InvalidStateError");

    // 4. HumanPlayer normal flow & pendingAction buffer
    HumanPlayer human(0, "Alice", 100);
    check(human.getId() == 0 && human.getChips() == 100 &&
          human.getStatus() == PlayerStatus::Active,
          "HumanPlayer: initial getters mismatch");

    human.submitAction(Action(ActionType::Call, 20));
    bool caughtDoubleSubmit = false;
    try {
        human.submitAction(Action(ActionType::Fold, 0));
    } catch (const InvalidStateError&) {
        caughtDoubleSubmit = true;
    }
    check(caughtDoubleSubmit, "HumanPlayer: double submitAction() must throw InvalidStateError");

    Action stepped = human.step(table, legal, rng);
    check(stepped.getType() == ActionType::Call && stepped.getAmount() == 20,
          "HumanPlayer: step() should return submitted action");

    // 5. receiveCard, commitChips, resetRoundBet, fold, settleHand
    Card c1{Suit::Spades, Rank::Ace};
    human.receiveCard(c1);
    check(human.getPocketCards().size() == 1, "Player: receiveCard should add a card");

    bool caughtBadCommitZero = false;
    try {
        human.commitChips(0);
    } catch (const InvalidStateError&) {
        caughtBadCommitZero = true;
    }
    check(caughtBadCommitZero, "Player: commitChips(0) must throw InvalidStateError");

    bool caughtBadCommitOver = false;
    try {
        human.commitChips(101);
    } catch (const InvalidStateError&) {
        caughtBadCommitOver = true;
    }
    check(caughtBadCommitOver, "Player: commitChips(> chips) must throw InvalidStateError");

    human.commitChips(40);
    check(human.getChips() == 60 && human.getRoundBet() == 40 && human.getTotalBet() == 40,
          "Player: commitChips(40) should update chips and bets");

    human.resetRoundBet();
    check(human.getRoundBet() == 0 && human.getTotalBet() == 40,
          "Player: resetRoundBet should only reset roundBet");

    // All-in transition
    human.commitChips(60);
    check(human.getChips() == 0 && human.getStatus() == PlayerStatus::AllIn,
          "Player: committing all chips should set status to AllIn");

    // Negative payout
    bool caughtNegPayout = false;
    try {
        human.settleHand(-1);
    } catch (const InvalidStateError&) {
        caughtNegPayout = true;
    }
    check(caughtNegPayout, "Player: settleHand(< 0) must throw InvalidStateError");

    // Eliminate player via settleHand(0) with 0 chips
    human.settleHand(0);
    check(human.getStatus() == PlayerStatus::Eliminated,
          "Player: settleHand(0) with 0 chips must set status to Eliminated");

    // Eliminated player guards
    bool caughtElimCard = false;
    try {
        human.receiveCard(c1);
    } catch (const InvalidStateError&) {
        caughtElimCard = true;
    }
    check(caughtElimCard, "Player: eliminated player receiveCard must throw InvalidStateError");

    bool caughtElimCommit = false;
    try {
        human.commitChips(1);
    } catch (const InvalidStateError&) {
        caughtElimCommit = true;
    }
    check(caughtElimCommit, "Player: eliminated player commitChips must throw InvalidStateError");

    bool caughtElimFold = false;
    try {
        human.fold();
    } catch (const InvalidStateError&) {
        caughtElimFold = true;
    }
    check(caughtElimFold, "Player: eliminated player fold must throw InvalidStateError");

    // 6. BotPlayer null strategy guards
    bool caughtNullCtor = false;
    try {
        BotPlayer badBot(1, "Bot", 100, nullptr);
    } catch (const InvalidStateError&) {
        caughtNullCtor = true;
    }
    check(caughtNullCtor, "BotPlayer: null strategy in constructor must throw InvalidStateError");

    BotPlayer bot(1, "Bot", 100, new RandomStrategy());
    bool caughtNullSet = false;
    try {
        bot.setStrategy(nullptr);
    } catch (const InvalidStateError&) {
        caughtNullSet = true;
    }
    check(caughtNullSet, "BotPlayer: setStrategy(nullptr) must throw InvalidStateError");

    bot.setStrategy(new MonteCarloStrategy(10));
    check(!strcmp(bot.getStrategyName(), "MonteCarlo"), "BotPlayer: setStrategy should update strategy name");
}

void GameTester::testGameTable() {
    GameTable table;
    RandomGenerator rng(123);

    // 1. Initial empty table state
    check(table.getPlayerCount() == 0, "GameTable: initial playerCount should be 0");
    check(table.getDealerIndex() == -1, "GameTable: initial dealerIndex should be -1");
    check(table.getNextPlayerIndex(0) == -1, "GameTable: getNextPlayerIndex on empty table should be -1");
    check(table.getNextNonEliminatedIndex(0) == -1, "GameTable: getNextNonEliminatedIndex on empty table should be -1");
    check(table.getNextActivePlayerIndex(0) == -1, "GameTable: getNextActivePlayerIndex on empty table should be -1");

    // 2. Adding null player must throw InvalidStateError
    bool caughtNullPlayer = false;
    try {
        table.addPlayer(nullptr);
    } catch (const InvalidStateError&) {
        caughtNullPlayer = true;
    }
    check(caughtNullPlayer, "GameTable: addPlayer(nullptr) must throw InvalidStateError");

    // 3. prepareHand with < 2 non-eliminated players must throw InvalidStateError
    table.addPlayer(new HumanPlayer(0, "P0", 1000));
    bool caughtTooFewPlayers = false;
    try {
        table.prepareHand(rng);
    } catch (const InvalidStateError&) {
        caughtTooFewPlayers = true;
    }
    check(caughtTooFewPlayers, "GameTable: prepareHand with 1 player must throw InvalidStateError");

    // 4. Add more players and check getters & counts
    table.addPlayer(new BotPlayer(1, "P1", 1000, new RandomStrategy()));
    table.addPlayer(new BotPlayer(2, "P2", 1000, new RandomStrategy()));
    check(table.getPlayerCount() == 3, "GameTable: playerCount should be 3");
    check(table.getPlayer(0)->getId() == 0, "GameTable: getPlayer(0) mismatch");

    const GameTable& constTable = table;
    check(constTable.getPlayer(1)->getId() == 1, "GameTable: const getPlayer(1) mismatch");

    // 5. Out-of-bounds getPlayer must throw IndexError
    bool caughtBadIdx = false;
    try {
        table.getPlayer(3);
    } catch (const IndexError&) {
        caughtBadIdx = true;
    }
    check(caughtBadIdx, "GameTable: getPlayer(3) must throw IndexError");

    // 6. prepareHand deals 2 pocket cards and advances dealerIndex from -1 to 0
    table.prepareHand(rng);
    check(table.getDealerIndex() == 0, "GameTable: first prepareHand should set dealerIndex to 0");
    check(table.getCommunityCards().size() == 0, "GameTable: prepareHand should clear community cards");
    for (int i = 0; i < table.getPlayerCount(); ++i) {
        check(table.getPlayer(i)->getPocketCards().size() == 2,
              "GameTable: each non-eliminated player should receive 2 pocket cards");
    }

    // 7. Player status counts & next-index helpers
    table.getPlayer(1)->fold();
    check(table.countNonEliminatedPlayers() == 3, "GameTable: countNonEliminatedPlayers should still be 3 after fold");
    check(table.countActivePlayers() == 2, "GameTable: countActivePlayers should be 2 after fold");
    check(table.countInHandPlayers() == 2, "GameTable: countInHandPlayers should be 2 after fold");
    check(table.getNextPlayerIndex(0) == 1, "GameTable: getNextPlayerIndex(0) should be 1");
    check(table.getNextActivePlayerIndex(0) == 2, "GameTable: getNextActivePlayerIndex(0) should skip folded P1");

    // 8. dealCommunityCards normal & error paths
    bool caughtNonPosDeal = false;
    try {
        table.dealCommunityCards(0);
    } catch (const InvalidStateError&) {
        caughtNonPosDeal = true;
    }
    check(caughtNonPosDeal, "GameTable: dealCommunityCards(0) must throw InvalidStateError");

    table.dealCommunityCards(3);
    check(table.getCommunityCards().size() == 3, "GameTable: flop should deal 3 community cards");
    table.dealCommunityCards(1);
    table.dealCommunityCards(1);
    check(table.getCommunityCards().size() == 5, "GameTable: board should have 5 community cards");

    bool caughtTooManyCards = false;
    try {
        table.dealCommunityCards(1);
    } catch (const InvalidStateError&) {
        caughtTooManyCards = true;
    }
    check(caughtTooManyCards, "GameTable: dealing > 5 community cards must throw InvalidStateError");

    // 9. clear() resets table
    table.clear();
    check(table.getPlayerCount() == 0, "GameTable: clear should remove all players");
    check(table.getCommunityCards().size() == 0, "GameTable: clear should remove all community cards");
    check(table.getDealerIndex() == -1, "GameTable: clear should reset dealerIndex to -1");
}

void GameTester::testBettingRound() {
    GameTable table;
    RandomGenerator rng(7);
    table.addPlayer(new HumanPlayer(0, "P0", 200));
    table.addPlayer(new BotPlayer(1, "P1", 200, new RandomStrategy()));
    table.addPlayer(new BotPlayer(2, "P2", 200, new RandomStrategy()));

    BettingRound round(table);

    // 1. applyAction before start() (currentPlayerIndex_ == -1) must throw InvalidStateError
    bool caughtNoActive = false;
    try {
        round.applyAction(Action(ActionType::Check, 0));
    } catch (const InvalidStateError&) {
        caughtNoActive = true;
    }
    check(caughtNoActive, "BettingRound: applyAction with no active player must throw InvalidStateError");

    // 2. Start preflop round (dealer = 0, SB = 1 posts 10, BB = 2 posts 20, first to act = 0)
    table.prepareHand(rng);
    round.start(20, true);
    check(round.getCurrentBet() == 20, "BettingRound: preflop currentBet should be big blind (20)");
    check(round.getCurrentPlayerIndex() == 0, "BettingRound: preflop should start left of BB (index 0)");
    check(table.getPlayer(1)->getRoundBet() == 10, "BettingRound: SB should post 10");
    check(table.getPlayer(2)->getRoundBet() == 20, "BettingRound: BB should post 20");
    check(!round.isFinished(), "BettingRound: round should not be finished at start");

    // 3. Legal actions for P0 facing BB of 20
    LegalActions legal = round.getLegalActions();
    check(legal[ActionType::Fold], "BettingRound: Fold should be legal");
    check(!legal[ActionType::Check], "BettingRound: Check should NOT be legal when facing a bet");
    check(legal[ActionType::Call] && legal.getCallAmount() == 20, "BettingRound: Call(20) should be legal");
    check(legal[ActionType::Raise] && legal.getMinRaiseTo() == 40 && legal.getMaxRaiseTo() == 200,
          "BettingRound: Raise range should be [40, 200]");
    check(legal[ActionType::AllIn], "BettingRound: AllIn should be legal");

    // 4. Illegal action (Check while facing a bet) must throw InvalidActionError
    bool caughtIllegalCheck = false;
    try {
        round.applyAction(Action(ActionType::Check, 0));
    } catch (const InvalidActionError& e) {
        caughtIllegalCheck = (e.getPlayerId() == 0);
    }
    check(caughtIllegalCheck, "BettingRound: Check facing a bet must throw InvalidActionError");

    // 5. Out-of-bounds Raise must throw InvalidBetError
    bool caughtLowRaise = false;
    try {
        round.applyAction(Action(ActionType::Raise, 30)); // minRaiseTo is 40
    } catch (const InvalidBetError& e) {
        caughtLowRaise = (e.getAmount() == 30);
    }
    check(caughtLowRaise, "BettingRound: Raise below minRaiseTo must throw InvalidBetError");

    bool caughtHighRaise = false;
    try {
        round.applyAction(Action(ActionType::Raise, 250)); // maxRaiseTo is 200
    } catch (const InvalidBetError& e) {
        caughtHighRaise = (e.getAmount() == 250);
    }
    check(caughtHighRaise, "BettingRound: Raise above maxRaiseTo must throw InvalidBetError");

    // 6. Valid sequence: P0 calls 20, P1 folds, P2 checks -> round finished
    round.applyAction(Action(ActionType::Call, 20));
    check(round.getCurrentPlayerIndex() == 1, "BettingRound: turn should move to SB (index 1)");
    round.applyAction(Action(ActionType::Fold, 0));
    check(round.getCurrentPlayerIndex() == 2, "BettingRound: turn should move to BB (index 2)");
    check(round.getLegalActions()[ActionType::Check], "BettingRound: BB should be able to Check");
    round.applyAction(Action(ActionType::Check, 0));
    check(round.isFinished(), "BettingRound: preflop should be finished after BB checks");

    // 7. Postflop round: Bet / Check / Raise / AllIn
    round.start(20, false);
    check(round.getCurrentBet() == 0, "BettingRound: postflop currentBet should start at 0");
    check(round.getCurrentPlayerIndex() == 2, "BettingRound: postflop should start at first Active after dealer");
    check(round.getLegalActions()[ActionType::Bet], "BettingRound: Bet should be legal when currentBet is 0");
    check(round.getLegalActions().getMinRaiseTo() == 20, "BettingRound: postflop minRaiseTo should start at 1 big blind (20)");

    round.applyAction(Action(ActionType::Bet, 40));
    check(round.getCurrentBet() == 40, "BettingRound: currentBet should update to 40 after Bet");
    check(round.getCurrentPlayerIndex() == 0, "BettingRound: turn should move to P0");
    round.applyAction(Action(ActionType::AllIn, 180));
    check(table.getPlayer(0)->getStatus() == PlayerStatus::AllIn, "BettingRound: P0 should be AllIn");
    round.applyAction(Action(ActionType::Fold, 0));
    check(round.isFinished(), "BettingRound: round should finish when only 1 player remains in hand");
}

void GameTester::testPotManager() {
    GameTable table;
    HandEvaluator evaluator;
    PotManager potManager(table, evaluator);

    // 1. Empty table: getTotalPot() returns 0, distributePots() throws InvalidStateError
    check(potManager.getTotalPot() == 0, "PotManager: empty table pot should be 0");
    bool caughtEmptyTable = false;
    try {
        potManager.distributePots();
    } catch (const InvalidStateError&) {
        caughtEmptyTable = true;
    }
    check(caughtEmptyTable, "PotManager: distributePots on empty table must throw InvalidStateError");

    // 2. No players in hand (all folded) must throw InvalidStateError
    table.addPlayer(new HumanPlayer(0, "P0", 500));
    table.addPlayer(new BotPlayer(1, "P1", 500, new RandomStrategy()));
    table.addPlayer(new BotPlayer(2, "P2", 500, new RandomStrategy()));

    table.getPlayer(0)->commitChips(50);
    table.getPlayer(1)->commitChips(50);
    table.getPlayer(2)->commitChips(50);
    check(potManager.getTotalPot() == 150, "PotManager: getTotalPot should sum all totalBets (150)");

    table.getPlayer(0)->fold();
    table.getPlayer(1)->fold();
    table.getPlayer(2)->fold();
    bool caughtNoInHand = false;
    try {
        potManager.distributePots();
    } catch (const InvalidStateError&) {
        caughtNoInHand = true;
    }
    check(caughtNoInHand, "PotManager: distributePots with 0 players in hand must throw InvalidStateError");

    // 3. Single survivor fast path (everyone else folded)
    table.clear();
    table.addPlayer(new HumanPlayer(0, "P0", 500));
    table.addPlayer(new BotPlayer(1, "P1", 500, new RandomStrategy()));
    table.addPlayer(new BotPlayer(2, "P2", 500, new RandomStrategy()));

    table.getPlayer(0)->commitChips(40);
    table.getPlayer(1)->commitChips(100);
    table.getPlayer(2)->commitChips(100);
    table.getPlayer(0)->fold();
    table.getPlayer(2)->fold();
    // P1 is the only player left in hand; total pot = 240
    potManager.distributePots();
    check(table.getPlayer(0)->getChips() == 460, "PotManager: folded P0 should keep 460");
    check(table.getPlayer(1)->getChips() == 640, "PotManager: sole survivor P1 should win 240 (400 + 240 = 640)");
    check(table.getPlayer(2)->getChips() == 400, "PotManager: folded P2 should keep 400");
    check(potManager.getTotalPot() == 0, "PotManager: pot should be 0 after settleHand");

    // 4. Showdown with main pot + side pot (needs 5 community cards & 2 pocket cards per eligible player)
    table.clear();
    table.addPlayer(new HumanPlayer(0, "P0", 100)); // All-in short stack (100)
    table.addPlayer(new BotPlayer(1, "P1", 300, new RandomStrategy())); // Covers 300
    table.addPlayer(new BotPlayer(2, "P2", 300, new RandomStrategy())); // Covers 300

    RandomGenerator rng(1);
    table.prepareHand(rng);      // deals 2 pocket cards to each player & sets dealerIndex_ = 0
    table.dealCommunityCards(5); // deals 5 community cards

    table.getPlayer(0)->commitChips(100); // All-in for 100
    table.getPlayer(1)->commitChips(300); // All-in for 300
    table.getPlayer(2)->commitChips(300); // All-in for 300
    check(potManager.getTotalPot() == 700, "PotManager: showdown pot should be 700");

    potManager.distributePots();
    int totalChipsAfter = table.getPlayer(0)->getChips()
                        + table.getPlayer(1)->getChips()
                        + table.getPlayer(2)->getChips();
    check(totalChipsAfter == 700, "PotManager: total chips must be conserved after main/side pot distribution");
    check(potManager.getTotalPot() == 0, "PotManager: pot should be 0 after showdown settlement");
}

void GameTester::testBotStrategies() {
    // 1. MonteCarloStrategy constructor validation
    bool caughtZeroSims = false;
    try {
        MonteCarloStrategy bad(0);
    } catch (const InvalidStateError&) {
        caughtZeroSims = true;
    }
    check(caughtZeroSims, "MonteCarloStrategy: simulationCount <= 0 must throw InvalidStateError");

    bool caughtNegSims = false;
    try {
        MonteCarloStrategy bad(-50);
    } catch (const InvalidStateError&) {
        caughtNegSims = true;
    }
    check(caughtNegSims, "MonteCarloStrategy: negative simulationCount must throw InvalidStateError");

    // 2. Setup table with 2 players (preflop)
    GameTable table;
    RandomGenerator rng(99);
    table.addPlayer(new BotPlayer(0, "Bot0", 500, new MonteCarloStrategy(50)));
    table.addPlayer(new BotPlayer(1, "Bot1", 500, new RandomStrategy()));
    table.prepareHand(rng);

    BettingRound round(table);
    round.start(20, true);
    LegalActions legal = round.getLegalActions();
    const Player& actingPlayer = *table.getPlayer(round.getCurrentPlayerIndex());

    // 3. Test MonteCarloStrategy::decide returns a legal action
    MonteCarloStrategy mc(50); // small count so tests stay fast
    check(!strcmp(mc.getName(), "MonteCarlo"), "MonteCarloStrategy: getName mismatch");
    Action mcAction = mc.decide(actingPlayer, table, legal, rng);
    check(mcAction.getType() != ActionType::None && legal[mcAction.getType()],
          "MonteCarloStrategy: decide must return a legal action");

    // 4. Test MonteCarloStrategy with 0 opponents (everyone else folded)
    int otherIdx = table.getNextPlayerIndex(round.getCurrentPlayerIndex());
    table.getPlayer(otherIdx)->fold();
    Action soloAction = mc.decide(actingPlayer, table, legal, rng);
    check(soloAction.getType() == ActionType::Call &&
        soloAction.getAmount() == legal.getCallAmount(),
        "MonteCarloStrategy: with 0 opponents and no Check, must return Call"); 
}

void GameTester::testGameEngine() {
    GameConfig config(2, 1000, 20, 10, 20, 42);
    GameEngine engine(config);

    // 1. Initial state before start()
    check(engine.getStage() == GameStage::NotStarted,
          "GameEngine: initial stage should be NotStarted");
    check(engine.getCurrentBigBlind() == 20,
          "GameEngine: initial big blind should match config (20)");
    check(engine.getCompletedHands() == 0,
          "GameEngine: initial completedHands should be 0");
    check(!engine.isPaused(),
          "GameEngine: should not be paused initially");

    // 2. startGame() sets up human + bots, deals preflop
    engine.startGame();
    check(engine.getTable().getPlayerCount() == 3,
          "GameEngine: start() should create 1 human + 2 bots");
    check(engine.getStage() == GameStage::Preflop,
          "GameEngine: stage after startGame() should be Preflop");
    check(engine.getTable().getPlayer(0)->getPocketCards().size() == 2,
          "GameEngine: human should receive 2 pocket cards on start()");

    // 3. pauseGame() / resumeGame()
    engine.pauseGame();
    check(engine.isPaused(), "GameEngine: pauseGame() should set isPaused() to true");
    engine.resumeGame();
    check(!engine.isPaused(), "GameEngine: resumeGame() should set isPaused() to false");

    // 4. setBotStrategy() valid & invalid cases
    engine.setBotStrategy(1, StrategyType::TightStrategy);
    check(engine.getTable().getPlayer(1)->getId() == 1,
          "GameEngine: bot 1 should remain valid after setBotStrategy");

    bool caughtBadBotIdx = false;
    try {
        engine.setBotStrategy(99, StrategyType::RandomStrategy);
    } catch (const IndexError&) {
        caughtBadBotIdx = true;
    }
    check(caughtBadBotIdx,
          "GameEngine: setBotStrategy with out-of-bounds index must throw IndexError");

    // 5. Play out one hand via makeStep() and submitAction()
    int maxSteps = 200;
    int steps = 0;
    while (engine.getStage() != GameStage::HandFinished &&
           engine.getStage() != GameStage::GameFinished &&
           steps < maxSteps) {
        if (engine.getStage() == GameStage::Preflop ||
            engine.getStage() == GameStage::Flop ||
            engine.getStage() == GameStage::Turn ||
            engine.getStage() == GameStage::River) {
            int currentIdx = engine.getBettingRound().getCurrentPlayerIndex();
            if (!engine.getBettingRound().isFinished() &&
                currentIdx >= 0 &&
                engine.getTable().getPlayer(currentIdx)->getId() == 0) {
                LegalActions legal = engine.getBettingRound().getLegalActions();
                if (legal[ActionType::Check]) {
                    engine.submitHumanAction(Action(ActionType::Check, 0));
                } else if (legal[ActionType::Call]) {
                    engine.submitHumanAction(Action(ActionType::Call, legal.getCallAmount()));
                } else {
                    engine.submitHumanAction(Action(ActionType::Fold, 0));
                }
            }
        }
        engine.makeStep();
        ++steps;
    }

    check(engine.getCompletedHands() == 1,
          "GameEngine: completedHands should be 1 after finishing a hand");
    check(engine.getStage() == GameStage::HandFinished ||
          engine.getStage() == GameStage::GameFinished,
          "GameEngine: stage should reach HandFinished or GameFinished");

    // 6. Verify chip conservation across the table
    int totalChips = 0;
    for (int i = 0; i < engine.getTable().getPlayerCount(); ++i) {
        totalChips += engine.getTable().getPlayer(i)->getChips();
    }
    check(totalChips == 3000,
          "GameEngine: total chips must be conserved after a hand (3000)");
}

bool GameTester::runAll() {
    passedTests_ = 0;
    failedTests_ = 0;
    failureMessages_.clear();

    testArray();
    testGameConfig();
    testCardsAndDeck();
    testHandRank();
    testPlayer();
    testGameTable();
    testBettingRound();
    testPotManager();
    testHandEvaluator();
    testSimpleStrategies();
    testBotStrategies();
    testGameEngine();

    

    return failedTests_ == 0;
}

const char* GameTester::getFailureMessage(int index) const {
    if (index < 0 || index >= failureMessages_.size()) 
        throw IndexError(index, failureMessages_.size());
    return &failureMessages_[index][0];
} 

// ... Misha's part ...

void GameTester::testCardsAndDeck() {
    Card ace{Suit::Hearts, Rank::Ace};
    Card secondAce{Suit::Clubs, Rank::Ace};
    Card king{Suit::Hearts, Rank::King};
    Card copy = ace;

    check(ace == copy, "Card: equal cards");
    check(ace != secondAce, "Card: different suits");
    check(ace != king, "Card: different ranks");

    Deck deck;
    check(deck.remaining() == PokerConstants::DECK_SIZE, "Deck: initial size");
    deck.draw();
    deck.burn();
    check(deck.remaining() == PokerConstants::DECK_SIZE - 2, "Deck: draw and burn");

    //перемешиваем оставшиеся карты
    RandomGenerator rng(42);
    deck.shuffle(rng);
    check(deck.remaining() == PokerConstants::DECK_SIZE - 2, "Deck: shuffle changed size");

    deck.reset();
    check(deck.remaining() == PokerConstants::DECK_SIZE, "Deck: reset");
    deck.shuffle(rng);

    //достаем все карты и проверяем, нет ли повторов
    Array<Card, PokerConstants::DECK_SIZE> cards;
    bool duplicate = false;
    for (int i = 0; i < PokerConstants::DECK_SIZE; i++) {
        Card card = deck.draw();
        for (int j = 0; j < cards.size(); j++) {
            if (card == cards[j]) {
                duplicate = true;
            }
        }
        cards.pushBack(card);
    }
    check(!duplicate, "Deck: duplicate card after shuffle");
    check(deck.empty(), "Deck: should be empty");

    bool caught = false;
    try {
        deck.draw();
    } catch (const DeckEmptyError&) {
        caught = true;
    }
    check(caught, "Deck: draw from empty deck");

    //для Монте-Карло убираем 5 известных карт
    for (int i = 0; i < 5; i++) {
        cards.popBack();
    }
    Deck shortDeck(cards);
    check(shortDeck.remaining() == 47, "Deck: expected 47 cards");
    check(shortDeck.draw() == cards[46], "Deck: wrong top card");
    check(cards.size() == 47, "Deck: original array changed");
}

void GameTester::testHandRank() {
    //у обоих пара десяток, отличается последний кикер
    int first[] = {10, 14, 12, 8, 0};
    int second[] = {10, 14, 12, 7, 0};
    HandRank a(HandCategory::OnePair, first);
    HandRank b(HandCategory::OnePair, second);
    HandRank same(HandCategory::OnePair, first);

    check(a > b, "HandRank: last kicker");
    check(b < a, "HandRank: lower kicker");
    check(a == same, "HandRank: equal hands");

    int pairs[] = {5, 3, 2, 0, 0};
    HandRank twoPairs(HandCategory::TwoPair, pairs);
    check(twoPairs > a, "HandRank: two pairs beat one pair");

    bool caught = false;
    try {
        a.getTieBreaker(PokerConstants::MAX_TIE_BREAKERS);
    } catch (const IndexError&) {
        caught = true;
    }
    check(caught, "HandRank: invalid kicker index");
}

void GameTester::testHandEvaluator() {
    HandEvaluator evaluator;
    Array<Card, PokerConstants::COMBINATION_SIZE> cards;
    //туз в этом стрите считается за единицу
    cards.pushBack({Suit::Hearts, Rank::Ace});
    cards.pushBack({Suit::Clubs, Rank::Two});
    cards.pushBack({Suit::Hearts, Rank::Three});
    cards.pushBack({Suit::Hearts, Rank::Four});
    cards.pushBack({Suit::Hearts, Rank::Five});
    HandRank hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::Straight, "HandEvaluator: A2345");
    check(hand.getTieBreaker(0) == 5, "HandEvaluator: five high straight");

    cards[1].suit_ = Suit::Hearts;
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::StraightFlush, "HandEvaluator: straight flush");
    check(hand.getTieBreaker(0) == 5, "HandEvaluator: five high straight flush");

    cards[1].rank_ = Rank::King;
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::Flush, "HandEvaluator: flush");
    check(hand.getTieBreaker(0) == 14 && hand.getTieBreaker(4) == 3, "HandEvaluator: flush order");

    cards[1].suit_ = Suit::Clubs;
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::HighCard, "HandEvaluator: high card");

    cards[1].rank_ = Rank::Ace;
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::OnePair && hand.getTieBreaker(1) == 5,
        "HandEvaluator: pair of aces with five kicker");

    cards[2] = {Suit::Clubs, Rank::Four};
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::TwoPair && hand.getTieBreaker(0) == 14 &&
        hand.getTieBreaker(1) == 4 && hand.getTieBreaker(2) == 5, "HandEvaluator: two pairs");

    cards[2] = {Suit::Spades, Rank::Ace};
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::ThreeOfAKind, "HandEvaluator: three aces");

    cards[3] = {Suit::Diamonds, Rank::Ace};
    hand = evaluator.evaluateFive(cards);
    check(hand.getCategory() == HandCategory::FourOfAKind && hand.getTieBreaker(1) == 5,
        "HandEvaluator: four aces with five kicker");

    cards[4] = cards[0];
    bool caught = false;
    try {
        evaluator.evaluateFive(cards);
    } catch (const EvaluationError&) {
        caught = true;
    }
    check(caught, "HandEvaluator: duplicate card");

    //из двух троек берем старшую, младшую используем как пару
    Array<Card, PokerConstants::SEVEN_CARD_COUNT> all;
    all.pushBack({Suit::Hearts, Rank::Two});
    all.pushBack({Suit::Clubs, Rank::Two});
    all.pushBack({Suit::Spades, Rank::Two});
    all.pushBack({Suit::Hearts, Rank::King});
    all.pushBack({Suit::Clubs, Rank::King});
    all.pushBack({Suit::Spades, Rank::King});
    all.pushBack({Suit::Hearts, Rank::Ace});
    hand = evaluator.evaluateBest(all);
    check(hand.getCategory() == HandCategory::FullHouse, "HandEvaluator: full house");
    check(hand.getTieBreaker(0) == 13 && hand.getTieBreaker(1) == 2, "HandEvaluator: kings over twos");

    Array<Card, PokerConstants::POCKET_CARDS> pocket;
    Array<Card, PokerConstants::BOARD_CARDS> board;
    pocket.pushBack({Suit::Clubs, Rank::Two});
    pocket.pushBack({Suit::Hearts, Rank::Two});
    caught = false;
    try {
        evaluator.evaluate(pocket, board);
    } catch (const EvaluationError&) {
        caught = true;
    }
    check(caught, "HandEvaluator: not enough cards on preflop");

    board.pushBack({Suit::Hearts, Rank::Ten});
    board.pushBack({Suit::Hearts, Rank::Jack});
    board.pushBack({Suit::Hearts, Rank::Queen});
    hand = evaluator.evaluate(pocket, board);
    check(hand.getCategory() == HandCategory::OnePair, "HandEvaluator: pair on flop");
    board.pushBack({Suit::Hearts, Rank::King});
    hand = evaluator.evaluate(pocket, board);
    check(hand.getCategory() == HandCategory::Flush, "HandEvaluator: flush on turn");

    //лучшая комбинация полностью на столе
    board.pushBack({Suit::Hearts, Rank::Ace});
    hand = evaluator.evaluate(pocket, board);
    check(hand.getCategory() == HandCategory::RoyalFlush, "HandEvaluator: royal flush on board");
}

void GameTester::testSimpleStrategies() {
    GameTable table;
    RandomGenerator rng(42);
    table.addPlayer(new HumanPlayer(0, "P0", 200));
    table.addPlayer(new HumanPlayer(1, "P1", 200));
    table.addPlayer(new HumanPlayer(2, "P2", 200));
    table.prepareHand(rng);
    BettingRound round(table);
    round.start(20, true);
    LegalActions legal = round.getLegalActions();
    Player& player = *table.getPlayer(round.getCurrentPlayerIndex());

    RandomStrategy random;
    TightStrategy tight;
    AggressiveStrategy aggressive;

    bool valid = true;
    for (int i = 0; i < 50; i++) {
        Action action = random.decide(player, table, legal, rng);
        ActionType type = action.getType();
        if (type == ActionType::None || type == ActionType::Count || !legal[type]) {
            valid = false;
        }
    }
    check(valid, "RandomStrategy: illegal action");

    LegalActions empty;
    bool caught = false;
    try {
        random.decide(player, table, empty, rng);
    } catch (const InvalidStateError&) {
        caught = true;
    }
    check(caught, "RandomStrategy: no legal actions");

    //задаем карты вручную
    player.prepareHand();
    player.receiveCard({Suit::Hearts, Rank::Ace});
    player.receiveCard({Suit::Clubs, Rank::Ace});
    Action action = tight.decide(player, table, legal, rng);
    check(action.getType() == ActionType::Raise && action.getAmount() == legal.getMinRaiseTo(),
        "TightStrategy: raise with aces");

    //колл 20 при 200 фишках, ровно 10%
    player.prepareHand();
    player.receiveCard({Suit::Hearts, Rank::Eight});
    player.receiveCard({Suit::Clubs, Rank::Eight});
    action = tight.decide(player, table, legal, rng);
    check(action.getType() == ActionType::Call && action.getAmount() == 20,
        "TightStrategy: call with eights");
    action = aggressive.decide(player, table, legal, rng);
    check(action.getType() == ActionType::Raise, "AggressiveStrategy: raise with eights");

    player.prepareHand();
    player.receiveCard({Suit::Hearts, Rank::Seven});
    player.receiveCard({Suit::Clubs, Rank::Two});
    action = tight.decide(player, table, legal, rng);
    check(action.getType() == ActionType::Fold, "TightStrategy: fold with 72");

    //одинаковый seed, чтобы заранее знать когда будет блеф
    RandomGenerator expected(15);
    RandomGenerator actual(15);
    bool correct = true;
    for (int i = 0; i < 50; i++) {
        bool bluff = expected.nextDouble() < 0.25;
        action = aggressive.decide(player, table, legal, actual);
        if (bluff && action.getType() != ActionType::Raise) {
            correct = false;
        }
        if (!bluff && action.getType() != ActionType::Call) {
            correct = false;
        }
    }
    check(correct, "AggressiveStrategy: bluff or cheap call with 72");
}
