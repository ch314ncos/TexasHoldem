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

    const char* what() const noexcept override { return message_; };
    virtual const char* getType() const = 0;
};

class ContainerError : public Error {
public:
    explicit ContainerError(const char* message);
    const char* getType() const override { return "ContainerError"; }
};

class IndexError : public ContainerError {
    int index_;
    int size_;

public:
    IndexError(int index, int size);
    int getIndex() const { return index_; } 
    int getSize() const { return size_; }
    const char* getType() const override { return "IndexError"; }
};

class CapacityError : public ContainerError {
    int capacity_;

public:
    explicit CapacityError(int capacity);
    int getCapacity() const { return capacity_; }
    const char* getType() const override { return "CapacityError"; }
};

class GameError : public Error {
public:
    explicit GameError(const char* message);
    const char* getType() const override { return "GameError"; }
};

class InvalidActionError : public GameError {
    int playerId_;
    char action_[32];

public:
    InvalidActionError(int playerId, const char* action, const char* message);
    int getPlayerId() const { return playerId_; }
    const char* getAction() const { return action_; }  
    const char* getType() const override { return "InvalidActionError"; }
};

class InvalidBetError : public InvalidActionError {
    int amount_;

public:
    InvalidBetError(int playerId, const char* action, int amount, const char* message);
    int getAmount() const { return amount_; }
    const char* getType() const override { return "InvalidBetError"; }
};

class ConfigurationError : public Error {
public:
    explicit ConfigurationError(const char* message);
    const char* getType() const override { return "ConfigurationError"; }
};

class EvaluationError : public Error {
public:
    explicit EvaluationError(const char* message);
    const char* getType() const override { return "EvaluationError"; } 
};

class DeckEmptyError : public Error {
public:
    DeckEmptyError();
    const char* getType() const override { return "DeckEmptyError"; }
};

class InvalidStateError : public Error {
public:
    explicit InvalidStateError(const char* message);
    const char* getType() const override { return "InvalidStateError"; }
};

// --------------- Array & RandomGenerator ---------------

template <class T>
class Array {
    T* data_;
    int size_;
    int capacity_;

public:
    explicit Array(int capacity);
    Array(const Array& other);
    Array& operator=(const Array& other);
    ~Array();

    void pushBack(const T& value);
    void popBack();
    T& operator[](int index);
    const T& operator[](int index) const;
    int size() const;
    int capacity() const;
    bool full() const;
    void clear();
};

template <class T>
Array<T>::Array(int capacity = 0)
    : data_(nullptr), size_(0), capacity_(capacity)
{
    if (capacity < 0)
        throw InvalidStateError("Array capacity cannot be negative");
    if (capacity > 0)
        data_ = new T[capacity_]();
}

template <class T>
Array<T>::Array(const Array& other)
    : data_(nullptr), size_(other.size_), capacity_(other.capacity_)
{
    if (capacity_ > 0) {
        data_ = new T[capacity_]();
        for (int i = 0; i < size_; ++i)
            data_[i] = other.data_[i];
    }
}

template <class T>
Array<T>& Array<T>::operator=(const Array& other) {
    if (this != &other) {
        T* newData = nullptr;
        if (other.capacity_ > 0) {
            newData = new T[other.capacity_]();
            for (int i = 0; i < other.size_; ++i)
                newData[i] = other.data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = other.capacity_;
        size_ = other.size_;
    }
    return *this;
}

template <class T>
Array<T>::~Array() {
    delete[] data_;
}

template <class T>
void Array<T>::pushBack(const T& value) {
    if (full())
        throw CapacityError(capacity_);
    data_[size_++] = value;
}

template <class T>
void Array<T>::popBack() {
    if (size_ == 0)
        throw ContainerError("Array is empty");
    data_[--size_] = T();
}

template <class T>
T& Array<T>::operator[](int index) {
    if (index < 0 || index >= size_) 
        throw IndexError(index, size_);
    return data_[index];
}

template <class T>
const T& Array<T>::operator[](int index) const {
    if (index < 0 || index >= size_)
        throw IndexError(index, size_);
    return data_[index];
}

template <class T>
int Array<T>::size() const {
    return size_;
}

template <class T>
int Array<T>::capacity() const {
    return capacity_;
}

template <class T>
bool Array<T>::full() const {
    return size_ == capacity_;
}

template <class T>
void Array<T>::clear() {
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
    const int DECK_SIZE = 52;
    const int SUIT_COUNT = 4;
    const int MIN_RANK = 2;
    const int MAX_RANK = 14;

    const int RANK_ARRAY_SIZE = MAX_RANK + 1;

    const int POCKET_CARDS = 2;//личные карты игрокаъ
    const int BOARD_CARDS = 5;//на столе
    const int COMBINATION_SIZE = 5;
    const int SEVEN_CARD_COUNT = POCKET_CARDS + BOARD_CARDS;//макс количество карт доступных для комбианции

    const int MAX_TIE_BREAKERS = 5;//макс число значений для сравнения комбинаций одного типа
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


struct Card {
    Suit suit_ = Suit::Clubs;
    Rank rank_ = Rank::Two;

    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;
};

class Deck {
private:
    Array<Card> cards_;

public :
    Deck();
    explicit Deck(const Array<Card>& cards);//коснтруктор для Монте-Карло
    Deck(const Deck&) = default;
    Deck& operator=(const Deck&) = default;
    ~Deck() = default;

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

    HandRank(const HandRank&) = default;
    HandRank& operator=(const HandRank&) = default;
    ~HandRank() = default;

    HandCategory getCategory() const;
    int getTieBreaker(int index) const;

    int compare(const HandRank&other) const;
    bool operator==(const HandRank& other) const;
    bool operator>(const HandRank& other) const;
    bool operator<(const HandRank& other) const;
};

class HandEvaluator {
public:
    HandEvaluator() = default;
    HandEvaluator(const HandEvaluator&) = default;
    HandEvaluator& operator=(const HandEvaluator&) = default;
    ~HandEvaluator() = default;

    HandRank evaluateFive(const Array<Card>& cards) const;//берет личные и те, что на столе, проверяет число и передает дальше
    HandRank evaluateBest(const Array<Card>& cards) const;//выбирает лучшую пятикарточную комбинацию из 5–7 доступных
    //объединяет личн и общ и вызыв evaluateBest
    HandRank evaluate(const Array<Card>& pocket, const Array<Card>& board) const;//проверяет, что ровно две личные карты и всего доступно минимум пять 
};
