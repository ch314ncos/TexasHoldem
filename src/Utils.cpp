#include "Utils.hpp"
#include <cstring>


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

const char* ContainerError::getType() const noexcept {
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

const char* IndexError::getType() const noexcept {
    return "IndexError";
}

CapacityError::CapacityError(int capacity)
    : ContainerError("Container capacity exceeded"), // same IndexError
      capacity_(capacity) 
{}

int CapacityError::getCapacity() const {
    return capacity_;
}

const char* CapacityError::getType() const noexcept {
    return "CapacityError";
}

GameError::GameError(const char* message)
    : Error(message) {}

const char* GameError::getType() const noexcept {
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

const char* InvalidActionError::getType() const noexcept {
    return "InvalidActionError";
}

InvalidBetError::InvalidBetError(int playerId, const char* action, int amount, const char* message)
    : InvalidActionError(playerId, action, message), amount_(amount) {}

int InvalidBetError::getAmount() const {
    return amount_;
}

const char* InvalidBetError::getType() const noexcept {
    return "InvalidBetError";
}

ConfigurationError::ConfigurationError(const char* message)
    : Error(message) 
{}

const char* ConfigurationError::getType() const noexcept {
    return "ConfigurationError";
}

EvaluationError::EvaluationError(const char* message)
    : Error(message) {}

const char* EvaluationError::getType() const noexcept {
    return "EvaluationError";
}

DeckEmptyError::DeckEmptyError()
    : Error("Deck is empty") 
{}

const char* DeckEmptyError::getType() const noexcept {
    return "DeckEmptyError";
}

InvalidStateError::InvalidStateError(const char* message)
    : Error(message) {}

const char* InvalidStateError::getType() const noexcept {
    return "InvalidStateError";
}



// ---------------------- Array & RandomGeneraator ---------------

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