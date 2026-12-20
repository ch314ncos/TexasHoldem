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
            Card card;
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
    for (int i = remaining() - 1; i > 0;i--) {
        Card& card = cards_[i];
        int j = rng.nextInt(0, i);
        Card temp = card;
        card = cards_[j];
        cards_[j] = temp;
    }
}

HandRank::HandRank() {
    category_ = HandCategory::HighCard;
    for (int i = 0; i < PokerConstants::MAX_TIE_BREAKERS; i++) {
        tieBreakers_[i] = 0;
    }
}
HandRank::HandRank(HandCategory category, const int* tieBreakers) {
    category_ = category;
    for (int i = 0; i < PokerConstants::MAX_TIE_BREAKERS; i++) {
        tieBreakers_[i] = tieBreakers[i];
    }
}
HandCategory HandRank::getCategory() const {
    return category_;
}
int HandRank::getTieBreaker(int index) const {
    if (index < 0||index >= PokerConstants::MAX_TIE_BREAKERS) {
        throw IndexError(index, PokerConstants::MAX_TIE_BREAKERS);
    }
    else {
        return tieBreakers_[index];
    }
}

int HandRank::compare(const HandRank& other) const {
    if (category_ > other.category_) {
        return 1;
    }else if(category_ < other.category_) {
        return -1;
    }
    else {
        for (int i = 0;i < PokerConstants::MAX_TIE_BREAKERS;i++) {
            if (tieBreakers_[i] > other.tieBreakers_[i]) {
                return 1;
            }
            if (tieBreakers_[i] < other.tieBreakers_[i]) {
                return -1;
            }
        }
        return 0;
    }
}
bool HandRank::operator==(const HandRank& other) const {
    return compare(other) == 0;
}
bool HandRank::operator>(const HandRank& other) const {
    return compare(other) > 0;
}
bool HandRank::operator<(const HandRank& other) const {
    return compare(other) < 0;
}

HandEvaluator::HandEvaluator() = default;
HandRank HandEvaluator::evaluate(const Array<Card, PokerConstants::POCKET_CARDS>& pocket, const Array<Card, PokerConstants::BOARD_CARDS>& board) const {
    if (pocket.size() != PokerConstants::POCKET_CARDS ||
        pocket.size() + board.size() < PokerConstants::COMBINATION_SIZE) {
        throw EvaluationError("Invalid number of cards");
    }
    Array <Card, PokerConstants::SEVEN_CARD_COUNT> cards;
    for (int i = 0; i < pocket.size();i++) {
        cards.pushBack(pocket[i]);
    }
    for (int i = 0; i < board.size();i++) {
        cards.pushBack(board[i]);
    }
    return evaluateBest(cards);
}
HandRank HandEvaluator::evaluateBest(const Array<Card, PokerConstants::SEVEN_CARD_COUNT>& cards) const {
    int n = cards.size();
    if (n < PokerConstants::COMBINATION_SIZE) {
        throw EvaluationError("Not enough cards");
    }
    HandRank best = HandRank();

    for (int i = 0;i < n - 4;i++) {
        for (int j = i + 1;j < n - 3;j++) {
            for (int k = j + 1;k < n - 2;k++) {
                for (int l = k + 1;l < n - 1;l++) {
                    for (int m = l + 1;m < n;m++) {
                        Array <Card, PokerConstants::COMBINATION_SIZE> combination;
                        int indices[] = { i, j, k, l, m };
                        for (int a : indices) {
                            combination.pushBack(cards[a]);
                        }
                        HandRank current = evaluateFive(combination);
                        if (current > best) {
                            best = current;
                        }
                    }
                }
            }
        }
    }
    return best;
}

HandRank HandEvaluator::evaluateFive(const Array<Card, PokerConstants::COMBINATION_SIZE>& cards) const {
    if (cards.size() != PokerConstants::COMBINATION_SIZE) {
        throw EvaluationError("Expected exactly five cards");
    }
    int rankCount[PokerConstants::RANK_ARRAY_SIZE] = {};//элементы массива ялвяются счетчиками достоинства
    //флэш
    bool isFlush = true;
    Suit firstSuit = cards[0].suit_;
    for (int i = 0;i < PokerConstants::COMBINATION_SIZE;i++) {
        int rank =static_cast<int>(cards[i].rank_);
        int suit = static_cast<int>(cards[i].suit_);
        if (rank < PokerConstants::MIN_RANK ||
            rank > PokerConstants::MAX_RANK ||
            suit < 0 || suit >= PokerConstants::SUIT_COUNT) {
            throw EvaluationError("Invalid card");
        }
        for (int j = 0; j < i; j++) {
            if (cards[i] == cards[j]) {//абсолютно одинаковые карты
                throw EvaluationError("Duplicate card");
            }
        }
        rankCount[rank]++;
        if (cards[i].suit_ != firstSuit) {
            isFlush = false;
        }
    }
    //стрит
    int consecutive = 0;//число последовательных достоинств подряд - для стрита
    int straightHigh = 0;//старшая карта стрита
    for (int r = PokerConstants::MIN_RANK; r <= PokerConstants::MAX_RANK; r++) {
        if (rankCount[r] > 0) {
            consecutive++;
        }
        else {
            consecutive = 0;
        }

        if (consecutive ==PokerConstants::COMBINATION_SIZE) {
            straightHigh = r;
        }
    }
    if (rankCount[14] == 1 && rankCount[2] == 1 && rankCount[3] == 1 && rankCount[4] == 1 && rankCount[5] == 1) {
        straightHigh = 5;//особый случай стрита
    }
    //наличие каре, троек, пар и одиночных карт
    int four = 0;
    int three = 0;
    int highPair = 0;
    int lowPair = 0;
    int singles[PokerConstants::COMBINATION_SIZE] = {};//достоинства одиночных карт
    int singleCount = 0;
    for (int i = PokerConstants::MAX_RANK;i >= PokerConstants::MIN_RANK;i--) {
        if (rankCount[i] == 4) {
            four = i;
        }
        else if (rankCount[i] == 3) {
            three = i;
        }
        else if (rankCount[i] == 2) {
            if (highPair == 0) {
                highPair = i;
            }
            else {
                lowPair = i;
            }
        }
        else if (rankCount[i] == 1) {
            singles[singleCount] = i;
            singleCount++;
        }
    }
    int tieBreakers[PokerConstants::MAX_TIE_BREAKERS] = {};
    //роял-Флэш 10,J,Q,K,A одной масти
    if (isFlush && straightHigh == PokerConstants::MAX_RANK) {
        return HandRank(HandCategory::RoyalFlush, tieBreakers);
    }
    if (isFlush && straightHigh != 0) {
        tieBreakers[0] = straightHigh;
        return HandRank(HandCategory::StraightFlush, tieBreakers);
    }
    if (four > 0) {
        tieBreakers[0] = four;
        tieBreakers[1] = singles[0];
        return HandRank(HandCategory::FourOfAKind, tieBreakers);
    }
    if (three > 0 && highPair > 0) {
        tieBreakers[0] = three;
        tieBreakers[1] = highPair;
        return HandRank(HandCategory::FullHouse, tieBreakers);
    }
    if (isFlush) {
        return HandRank(HandCategory::Flush, singles);
    }
    if (straightHigh!=0) {
        tieBreakers[0] = straightHigh;
        return HandRank(HandCategory::Straight, tieBreakers);
    }
    if (three > 0) {
        tieBreakers[0] = three;
        tieBreakers[1] = singles[0];
        tieBreakers[2] = singles[1];
        return HandRank(HandCategory::ThreeOfAKind, tieBreakers);
    }
    if (highPair > 0 && lowPair >0) {
        tieBreakers[0] = highPair ;
        tieBreakers[1] = lowPair;
        tieBreakers[2] = singles[0];
        return HandRank(HandCategory::TwoPair, tieBreakers);
    }
    if (highPair > 0) {
        tieBreakers[0] = highPair;
        tieBreakers[1] = singles[0];
        tieBreakers[2] = singles[1];
        tieBreakers[3] = singles[2];
        return HandRank(HandCategory::OnePair , tieBreakers);
    }
    else {
        return HandRank(HandCategory::HighCard, singles);
    }
}
