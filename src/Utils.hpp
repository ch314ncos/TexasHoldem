#pragma once

#include <exception>
#include <random>


// ... Sasha ...

// ------------------ Exceptions ------------------

class Error : public std::exception {
    char message_[256];

protected:
    explicit Error(const char* message);

public:
    virtual ~Error() noexcept = default;
    Error(const Error&) noexcept = default;
    Error& operator=(const Error&) noexcept = default;

    const char* what() const noexcept override;
    virtual const char* getType() const = 0;
};

class ContainerError : public Error {
public:
    explicit ContainerError(const char* message);
    const char* getType() const override;
};

class IndexError : public ContainerError {
    int index_;
    int size_;

public:
    IndexError(int index, int size);
    int getIndex() const;
    int getSize() const;
    const char* getType() const override;
};

class CapacityError : public ContainerError {
    int capacity_;

public:
    explicit CapacityError(int capacity);
    int getCapacity() const;
    const char* getType() const override;
};

class GameError : public Error {
public:
    explicit GameError(const char* message);
    const char* getType() const override;
};

class InvalidActionError : public GameError {
    int playerId_;
    const char* action_;

public:
    InvalidActionError(int playerId, const char* action, const char* message);
    int getPlayerId() const;
    const char* getAction() const;
    const char* getType() const override;
};

class InvalidBetError : public InvalidActionError {
    int amount_;

public:
    InvalidBetError(int playerId, const char* action, int amount, const char* message);
    int getAmount() const;
    const char* getType() const override;
};

class ConfigurationError : public Error {
public:
    explicit ConfigurationError(const char* message);
    const char* getType() const override;
};

class EvaluationError : public Error {
public:
    explicit EvaluationError(const char* message);
    const char* getType() const override;
};

class DeckEmptyError : public Error {
public:
    DeckEmptyError();
    const char* getType() const override;
};

class InvalidStateError : public Error {
public:
    explicit InvalidStateError(const char* message);
    const char* getType() const override;
};

// --------------- Array & RandomGenerator ---------------

template <class T, int N>
class Array {
    T data_[N];
    int size_;

public:
    Array();
    void pushBack(const T& value);
    void popBack();
    T& operator[](int index);
    const T& operator[](int index) const;
    int size() const;
    bool full() const;
    void clear();
};

template <class T, int N>
Array<T, N>::Array()
    : data_{}, size_(0)
{}

template <class T, int N>
void Array<T, N>::pushBack(const T& value) {
    if (full())
        throw CapacityError(N);
    data_[size_++] = value;
}

template <class T, int N>
void Array<T, N>::popBack() {
    if (size_ == 0)
        throw ContainerError("Array is empty");
    data_[--size_] = T();
}

template <class T, int N>
T& Array<T, N>::operator[](int index) {
    if (index < 0 || index >= size_) 
        throw IndexError(index, size_);
    return data_[index];
}

template <class T, int N>
const T& Array<T, N>::operator[](int index) const {
    if (index < 0 || index >= size_)
        throw IndexError(index, size_);
    return data_[index];
}

template <class T, int N>
int Array<T, N>::size() const {
    return size_;
}

template <class T, int N>
bool Array<T, N>::full() const {
    return size_ == N;
}

template <class T, int N>
void Array<T, N>::clear() {
    while (size_ > 0)
        data_[--size_] = T();
}

class RandomGenerator {
    std::mt19937 generator_;

public:
    RandomGenerator(unsigned int seed);
    void setSeed(unsigned int seed);
    unsigned int next();
    int nextInt(int min, int max);
    double nextDouble();
};


// ... Misha ...

namespace PokerConstants {
    constexpr int DECK_SIZE = 52;
    constexpr int SUIT_COUNT = 4;
    constexpr int MIN_RANK = 2;
    constexpr int MAX_RANK = 14;

    constexpr int RANK_ARRAY_SIZE = MAX_RANK + 1;

    constexpr int POCKET_CARDS = 2;//личные карты игрокаъ
    constexpr int BOARD_CARDS = 5;//на столе
    constexpr int COMBINATION_SIZE = 5;
    constexpr int SEVEN_CARD_COUNT = POCKET_CARDS + BOARD_CARDS;//макс количество карт доступных для комбианции

    constexpr int MAX_TIE_BREAKERS = 5;//макс число значений для сравнения комбинаций одного типа
}

enum class Suit {
    Clubs,
    Diamonds,
    Hearts,
    Spades
};

enum class Rank {
    Two = PokerConstants::MIN_RANK,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    Nine,
    Ten,
    Jack,
    Queen,
    King,
    Ace
};


//class Card {};
struct Card {
    Suit suit_ = Suit::Clubs;
    Rank rank_ = Rank::Two;

    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;
};

class Deck {
private:
    Array<Card, PokerConstants::DECK_SIZE> cards_;

public :
    Deck();
    void  reset();
    void shuffle(RandomGenerator& rng);
    Card draw();//достает верхунюю карту из колоды
    void burn();//убирает верхнюю карту

    int remaining() const;//оставшиеся в колоде
    bool empty() const;
};

enum class HandCategory {
    HighCard,
    OnePair,
    TwoPair,
    ThreeOfAKind,
    Straight,
    Flush,
    FullHouse,
    FourOfAKind,//каре
    StraightFlush,
    RoyalFlush
};

class HandRank {
private:
    HandCategory category_;
    int tieBreakers_[PokerConstants::MAX_TIE_BREAKERS];//хранит доп критерии оценивания,
                                                       //например достоинство пары, первый...третий кикер и тд
public:
    HandRank();
    HandRank(HandCategory category, const int* tieBreakers);
    HandCategory getCategory() const;
    int getTieBreaker(int index) const;

    int compare(const HandRank&other) const;
    bool operator==(const HandRank& other) const;
    bool operator>(const HandRank& other) const;
    bool operator<(const HandRank& other) const;
};

class HandEvaluator {
public:
    HandEvaluator();
    HandRank evaluateFive(const Array<Card, PokerConstants::COMBINATION_SIZE>& cards) const;//берет личные и те, что на столе, проверяет число и передает дальше
    HandRank evaluateBest(const Array<Card, PokerConstants::SEVEN_CARD_COUNT>& cards) const;//выбирает лучшую пятикарточную комбинацию из 5–7 доступных
    HandRank evaluate(const Array<Card, PokerConstants::POCKET_CARDS>& pocket, const Array<Card, PokerConstants::BOARD_CARDS>& board) const;//проверяет, что ровно две личные карты и всего доступно минимум пять 
};
