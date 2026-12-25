#include "GameTester.hpp"
#include <cstdio>

GameTester::GameTester() : passed_(0), failed_(0) {}

void GameTester::check(bool cond, const char* msg) {
    if (cond)
        passed_++;
    else {
        failed_++;
        std::printf("FAIL: %s\n", msg);
    }
}

void GameTester::testArrayLoad() {
    const int N = 100000;

    Array<int> arr(N);
    for (int i = 0; i < N; i++) 
        arr.pushBack(i);

    bool ok = (arr.size() == N && arr.full());
    bool miss = false;
    for (int i = 0; i < N && !miss; i++) {
        if (arr[i] != i) {
            ok = false;
            miss = true;
        }
    }

    for (int i = 0; i < N; i++) 
        arr.popBack();

    check(ok && arr.size() == 0, "Array load test");
    std::printf("Array (%d elems): %s\n", N, (ok && arr.size() == 0) ? "OK" : "FAIL");
}

void GameTester::testHandEvaluatorLoad() {
    const int N = 100000;
    const char* names[10] = {
        "HighCard", "OnePair", "TwoPair", "ThreeOfAKind", "Straight",
        "Flush", "FullHouse", "FourOfAKind", "StraightFlush", "RoyalFlush"
    };

    HandEvaluator eval;
    Deck deck;
    RandomGenerator rng(2026);
    Array<Card> cards(7);
    int freq[10] = {};
    bool ok = true;

    clock_t t1 = clock();
    for (int i = 0; i < N; i++) {
        deck.reset();
        deck.shuffle(rng);
        cards.clear();
        for (int j = 0; j < 7; j++) {
            cards.pushBack(deck.draw());
        }
        try {
            HandRank r = eval.evaluateBest(cards);
            freq[static_cast<int>(r.getCategory())]++;
        } catch (const Error&) {
            ok = false;
        }
    }
    clock_t t2 = clock();
    double ms = 1000.0 * (t2 - t1) / CLOCKS_PER_SEC;

    check(ok, "HandEvaluator load test");
    std::printf("\nHandEvaluator (%d hands): %.2f ms\n", N, ms);
    for (int i = 0; i < 10; i++) {
        double pct = 100.0 * freq[i] / N;
        std::printf("%s %d (%.3f%%)\n", names[i], freq[i], pct);
    }
}

void GameTester::testEngine1000Hands() {
    const int HANDS = 1000;
    const int BOTS = 4;
    const int START_CHIPS = 1000;
    const int TOTAL_CHIPS = (BOTS + 1) * START_CHIPS;

    GameConfig cfg(BOTS, START_CHIPS, 20, 10, 20, 42);
    GameEngine engine(cfg);
    engine.startGame();
    engine.setBotStrategy(1, StrategyType::MonteCarloStrategy);
    engine.setBotStrategy(2, StrategyType::TightStrategy);
    engine.setBotStrategy(3, StrategyType::AggressiveStrategy);
    engine.setBotStrategy(4, StrategyType::RandomStrategy);

    int played = 0;
    bool chipsOk = true; // Amount of chips in the table is const
    bool stepsOk = true; // if more > 500 steps in a Hand, go for next Hand

    while (played < HANDS && stepsOk) {
        if (engine.getStage() == GameStage::GameFinished) {
            engine.startGame();
            engine.setBotStrategy(1, StrategyType::MonteCarloStrategy);
            engine.setBotStrategy(2, StrategyType::TightStrategy);
            engine.setBotStrategy(3, StrategyType::AggressiveStrategy);
            engine.setBotStrategy(4, StrategyType::RandomStrategy);
        }

        int steps = 0;
        while (engine.getStage() != GameStage::HandFinished &&
               engine.getStage() != GameStage::GameFinished &&
               steps <= 500) {
            GameStage st = engine.getStage();
            if (st >= GameStage::Preflop && st <= GameStage::River &&
                !engine.getBettingRound().isFinished() &&
                engine.getBettingRound().getCurrentPlayerIndex() == 0) 
                {
                engine.submitHumanAction(Action(ActionType::Fold, 0));
            }
            engine.makeStep();
            steps++;
        }

        if (steps > 500)
            stepsOk = false;
        else {
            int sum = 0;
            for (int i = 0; i < engine.getTable().getPlayerCount(); i++) 
                sum += engine.getTable().getPlayer(i)->getChips();

            if (sum != TOTAL_CHIPS) 
                chipsOk = false;

            played++;
            if (engine.getStage() == GameStage::HandFinished) 
                engine.makeStep();
        }
    }

    check(stepsOk && chipsOk, "GameEngine 1000 hands");
    std::printf("\nGameEngine (%d hands, %d bots): %s (stepsOk=%s, chipsOk=%s)\n",
                played, BOTS, (stepsOk && chipsOk) ? "OK" : "FAIL",
                stepsOk? "true" : "false", chipsOk ? "true" : "false");
}

bool GameTester::runAll() {
    passed_ = 0;
    failed_ = 0;

    testArrayLoad();
    testHandEvaluatorLoad();
    testEngine1000Hands();

    std::printf("\nPassed: %d, Failed: %d\n", passed_, failed_);
    return failed_ == 0;
}