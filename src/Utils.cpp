#include "Utils.hpp"
#include <cstring>


// ... Sasha's part ...

// ------------------ Exceptions ----------------------

Error::Error(const char* message) : message_{} {
    if (message) {
        std::strncpy(message_, message, sizeof(message_) - 1);
        message_[sizeof(message_) - 1] = '\0';
    }
}

const char* Error::what() const noexcept {
    return message_;
}

ContainerError::ContainerError(const char* message)
    : Error(message) 
{}

const char* ContainerError::getType() const {
    return "ContainerError";
}

IndexError::IndexError(int index, int size)
    : ContainerError("Index out of bounds"), // think of using lambda-function to pass formatted string
      index_(index),
      size_(size) 
{}

int IndexError::getIndex() const {
    return index_;
}

int IndexError::getSize() const {
    return size_;
}

const char* IndexError::getType() const {
    return "IndexError";
}

CapacityError::CapacityError(int capacity)
    : ContainerError("Container capacity exceeded"), // same IndexError
      capacity_(capacity) 
{}

int CapacityError::getCapacity() const {
    return capacity_;
}

const char* CapacityError::getType() const {
    return "CapacityError";
}

GameError::GameError(const char* message)
    : Error(message) {}

const char* GameError::getType() const {
    return "GameError";
}

InvalidActionError::InvalidActionError(int playerId, const char* action, const char* message)
    : GameError(message), playerId_(playerId), action_(action) 
{}

int InvalidActionError::getPlayerId() const {
    return playerId_;
}

const char* InvalidActionError::getAction() const {
    return action_;
}

const char* InvalidActionError::getType() const {
    return "InvalidActionError";
}

InvalidBetError::InvalidBetError(int playerId, const char* action, int amount, const char* message)
    : InvalidActionError(playerId, action, message), amount_(amount) {}

int InvalidBetError::getAmount() const {
    return amount_;
}

const char* InvalidBetError::getType() const {
    return "InvalidBetError";
}

ConfigurationError::ConfigurationError(const char* message)
    : Error(message) 
{}

const char* ConfigurationError::getType() const {
    return "ConfigurationError";
}

EvaluationError::EvaluationError(const char* message)
    : Error(message) {}

const char* EvaluationError::getType() const {
    return "EvaluationError";
}

DeckEmptyError::DeckEmptyError()
    : Error("Deck is empty") 
{}

const char* DeckEmptyError::getType() const {
    return "DeckEmptyError";
}

InvalidStateError::InvalidStateError(const char* message)
    : Error(message) {}

const char* InvalidStateError::getType() const {
    return "InvalidStateError";
}

// ------------------ Array & RandomGeneraator ---------------

RandomGenerator::RandomGenerator(unsigned int seed)
    : generator_(seed)
{}

void RandomGenerator::setSeed(unsigned int seed) {
    generator_.seed(seed);
}

unsigned int RandomGenerator::next() {
    return generator_();
}

int RandomGenerator::nextInt(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(generator_);
}

double RandomGenerator::nextDouble() {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(generator_);
}


// ... Misha's part ...

bool Card::operator==(const Card& other) const {
    if (other.suit_ == this->suit_ && other.rank_ == this->rank_) {
        return true;
    }
    else {
        return false;
    }   
}
bool Card::operator!=(const Card& other) const {
    return (other.suit_ != this->suit_ || other.rank_ != this->rank_);
}

Deck::Deck() {
    reset();
}

void Deck::reset() {
    cards_.clear();
    for (int s = 0;s < PokerConstants::SUIT_COUNT;s++) {
        for (int r = PokerConstants::MIN_RANK;r <= PokerConstants::MAX_RANK;r++) {
            Suit suit = static_cast<Suit>(s);
            Rank rank = static_cast<Rank>(r);
            Card card();
            card.rank_ = rank;
            card.suit_ = suit;

            cards_.pushBack(card);
               
        }
    }
}
int Deck::remaining() const {
    return this->cards_.size();
}

bool Deck::empty() const {
    return this->remaining() == 0;
}

Card Deck::draw() {
    if (empty()) {
        throw DeckEmptyError();
    }
    else {
        Card card = cards_[remaining() - 1];
        cards_.popBack();
        return card;
    }
}

void Deck::burn() {
    draw();//но ничего не возвращаем
}

void Deck::shuffle(RandomGenerator& rng) {

}
