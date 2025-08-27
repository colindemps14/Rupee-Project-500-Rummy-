#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <vector>
using namespace std;

// Struct for a card node in a linked list (like list node)
struct Card {
    string value;  // stores card value in the form of [AS], [10C], etc.
    Card* next;

    Card(string value1, Card* next1 = nullptr) {
        value = value1;
        next = next1;
    }
};

// struct to access the rank and suit individually for each card
struct CardInfo {
    string rank;  // rank 2-A
    char suit = ' ';    // Holds suits: spade, heart, diamond, club
};

// linked list class for hands, deck and discard river (similar to dynamic stack and queue implementation)
class CardLinkedList {
private:
    Card* head;

public:
    // Default Constructor
    CardLinkedList() {
        head = nullptr;
    }

    // Destructor to free memory
    ~CardLinkedList() {
        while (!isEmpty()) {
            drawCard();  // draws and deletes the cards until list is empty
        }
    }

    // function for adding cards to front/top of list
    void addCard(string value) {
        head = new Card(value, head);
    }

    // draw function for removing cards from front
    string drawCard() {
        if (isEmpty()) { //returns empty if list is empty
            return "";
        }
        Card* temp = head;
        string card = head->value;
        head = head->next;
        delete temp;
        return card;
    }

    // checking for empty list
    bool isEmpty() const {
        return head == nullptr;
    }

    // Print function
    void print() const {
        if (isEmpty()) {
            cout << "Empty." << endl;
            return;
        }
        Card* temp = head;
        while (temp) {
            cout << temp->value << " ";
            temp = temp->next;
        }
        cout << endl;
    }

    int count() const { //returns total # of elements in list
        int count = 0;
        Card* temp = head;
        while (temp) {
            count++;
            temp = temp->next;
        }
        return count;
    }

    Card* getHead() const { //returns the front of the list
        return head;
    }

    void removeCard(const string& cardValue) { // Removes a card from a list
        Card* current = head;
        Card* previous = nullptr;

        while (current != nullptr) { // moves through the list to find the specific element to remove
            if (current->value == cardValue) {
                if (previous == nullptr) {
                    head = current->next;  // updates front if removing first card
                }
                else {
                    previous->next = current->next;  // skips over current card
                }
                delete current;
                return;
            }
            previous = current;
            current = current->next;
        }
    }
};

// Functions
CardInfo cardInfo(const string& card); //returns the rank and suit of a card
int convertCardValue(const string& rank); //converts each card to its value sequentially for making runs
int cardPts(const string& card); //returns the point value for each card for tallying points
int totalScore(CardLinkedList& matches, CardLinkedList& hand); //calculates each players end score to determine winner
bool checkEnd(CardLinkedList& playerHand, CardLinkedList& deck, bool isDiscard, bool isLayingMatch = false); //makes sure game ends properly with a discard 
bool layMatch(CardLinkedList& hand, CardLinkedList& matches); //checks that a player can make a match and lays down the best matches (as many as possible)
void shuffleDeck(CardLinkedList& deck, string cards[], int numCards); //shuffles deck
void discardCard(CardLinkedList& hand, CardLinkedList& discardRiver); //discards players cards to river
void drawToHand(CardLinkedList& hand, CardLinkedList& deck, CardLinkedList& discardRiver, CardLinkedList& playerMatches, int drawChoice, int riverIndex = -1); //allows players to draw cards to their hand from either the river or the deck (river position set at -1 to start)
void declareWinner(CardLinkedList& player1Matches, CardLinkedList& player1Hand, CardLinkedList& player2Matches, CardLinkedList& player2Hand); //compares player scores to declare winner at the end
template <class T> void swapFunc(T& a, T& b);
void playGame();

int main() {
    playGame();
    return 0;
}

// Functions implementation

CardInfo cardInfo(const string& card) { // gets the rank and suit of a card using card info
    CardInfo info;
    string trimmedCard = card.substr(1, card.length() - 2);  // trims braces to only look at rank and suit
    info.rank = trimmedCard.substr(0, trimmedCard.length() - 1);  // gets rank
    info.suit = trimmedCard.back();  // gets suit
    return info;
}

int convertRankToValue(const string& rank) { // converts card rank to its sequential value for sequential matches
    if (rank == "J") return 11;
    if (rank == "Q") return 12;
    if (rank == "K") return 13;
    if (rank == "A") return 14;
    return stoi(rank);  // converts string to int for rank 2-10 since they have numeric representations
}

int cardPts(const string& card) { //gives point values for cards for score calculation
    CardInfo cardInfo = getCardInfo(card);
    if (cardInfo.rank == "A") return 15;  // 15 points for ace
    if (cardInfo.rank == "10" || cardInfo.rank == "J" || cardInfo.rank == "Q" || cardInfo.rank == "K") return 10;  // 10 points for 10 through king
    int rankValue = stoi(cardInfo.rank); // 2-9 is 5 points
    if (rankValue >= 2 && rankValue <= 9) return 5;
    return 0;
}

int totalScore(CardLinkedList& matches, CardLinkedList& hand) { // calculates player's total score when the round ends
    int score = 0;
    Card* current = matches.getHead();
    while (current) { // Adds points for the matches
        score += cardPts(current->value);
        current = current->next;
    }
    current = hand.getHead(); // subtracts points for the cards still in the player's hand
    while (current) {
        score -= cardPts(current->value);
        current = current->next;
    }
    return score;
}

bool checkGameEnd(CardLinkedList& playerHand, CardLinkedList& deck, bool isDiscard, bool isLayingMatch) {
    if (deck.isEmpty()) {
        cout << "The deck is empty. Game over." << endl;
        return true;
    }
    if (isDiscard && playerHand.isEmpty()) {
        cout << "Player's hand is empty after discarding. Game over." << endl;
        return true;
    }
    if (isLayingMatch && playerHand.count() <= 3) {
        return true;  // Return true to indicate that laying a match would end the game
    }
    return false;
}

// Lays down the best match in the player's matches and removes it from the player's hand
// Ensures the best match in the player's hand is laid down and moved to playerMatches
// Updated layBestMatch to accept three parameters
bool layBestMatch(CardLinkedList& hand, CardLinkedList& playerMatches) {
    vector<Card*> cards;
    Card* current = hand.getHead();

    // Convert linked list to vector for easier manipulation
    while (current) {
        cards.push_back(current);
        current = current->next;
    }

    // Manual Selection Sort by suit and rank
    for (size_t i = 0; i < cards.size() - 1; i++) {
        size_t minIndex = i;
        for (size_t j = i + 1; j < cards.size(); j++) {
            CardInfo infoMin = getCardInfo(cards[minIndex]->value);
            CardInfo infoJ = getCardInfo(cards[j]->value);
            if (infoJ.suit < infoMin.suit ||
                (infoJ.suit == infoMin.suit && convertRankToValue(infoJ.rank) < convertRankToValue(infoMin.rank))) {
                minIndex = j;
            }
        }
        if (minIndex != i) {
            swapFunc(cards[i], cards[minIndex]);
        }
    }

    vector<Card*> bestSet;
    vector<Card*> bestRun;
    bool matchFound = false;

    // Look for the best set (same rank)
    for (size_t i = 0; i < cards.size(); i++) {
        vector<Card*> currentSet = { cards[i] };
        CardInfo infoA = getCardInfo(cards[i]->value);
        for (size_t j = i + 1; j < cards.size(); j++) {
            CardInfo infoB = getCardInfo(cards[j]->value);
            if (infoA.rank == infoB.rank) {
                currentSet.push_back(cards[j]);
            }
        }
        if (currentSet.size() >= 3 && currentSet.size() > bestSet.size()) {
            bestSet = currentSet;
        }
    }

    // Look for the best run (sequential within the same suit)
    for (size_t i = 0; i < cards.size(); i++) {
        vector<Card*> currentRun = { cards[i] };
        CardInfo infoA = getCardInfo(cards[i]->value);
        int expectedRankValue = convertRankToValue(infoA.rank);

        for (size_t j = i + 1; j < cards.size(); j++) {
            CardInfo infoB = getCardInfo(cards[j]->value);
            if (infoA.suit == infoB.suit && convertRankToValue(infoB.rank) == expectedRankValue + 1) {
                currentRun.push_back(cards[j]);
                expectedRankValue++;
            }
            else if (infoA.suit == infoB.suit && convertRankToValue(infoB.rank) != expectedRankValue + 1) {
                break;  // Stop if the sequence is broken
            }
        }

        if (currentRun.size() >= 3 && currentRun.size() > bestRun.size()) {
            bestRun = currentRun;
        }
    }

    // Lay down the best set if available
    if (bestSet.size() >= 3) {
        cout << "Laying down best set:";
        for (Card* card : bestSet) {
            playerMatches.addCard(card->value);
            cout << " " << card->value;
            hand.removeCard(card->value);
        }
        cout << endl;
        matchFound = true;
    }

    // Lay down the best run if available
    if (bestRun.size() >= 3) {
        cout << "Laying down best run:";
        for (Card* card : bestRun) {
            playerMatches.addCard(card->value);
            cout << " " << card->value;
            hand.removeCard(card->value);
        }
        cout << endl;
        matchFound = true;
    }

    return matchFound;
}
// deck shuffling
void shuffleDeck(CardLinkedList& deck, string cards[], int numCards) {
    srand(time(0));  // seed with random time 0 to make sure deck is random on each run
    for (int i = 0; i < numCards; i++) {
        int randIndex = rand() % numCards;
        swapFunc(cards[i], cards[randIndex]);  // Shuffle the cards array
    }
    for (int i = 0; i < numCards; i++) {
        deck.addCard(cards[i]);  // add the shuffled array into the linked list
    }
}
// discard function to DR
void discardCard(CardLinkedList& hand, CardLinkedList& discardRiver) {
    if (hand.isEmpty()) {
        cout << "Your hand is empty! You can't discard a card." << endl; // Make sure hand isn't empty
        return;
    }

    int handSize = hand.count(); // Get size of player's hand
    cout << "Your hand: ";
    hand.print();

    int position;

    // Prompt the user until a valid position is entered
    while (true) {
        cout << "Enter the position of the card to discard from 0 to " << (handSize - 1) << ": ";
        cin >> position;

        // Check if the input position is valid
        if (position >= 0 && position < handSize) {
            break;  // Exit loop if position is valid
        }
        else {
            cout << "Invalid position. Please choose between 0 and " << (handSize - 1) << "." << endl;
        }
    }

    // Now we can remove the selected card from hand safely
    Card* temp = hand.getHead();
    Card* prev = nullptr;

    for (int i = 0; i < position; i++) {
        prev = temp;
        temp = temp->next;
    }

    string cardToDiscard = temp->value; // Get to the chosen card and remove it to the DR
    if (prev == nullptr) {
        hand.drawCard(); // Draw from head if it’s the first card
    }
    else {
        prev->next = temp->next;
        delete temp;
    }

    discardRiver.addCard(cardToDiscard); // Add card to the discard river
    cout << "You discarded: " << cardToDiscard << endl;
    cout << "Discard River: ";
    discardRiver.print();
}

// discard function to DR
void drawToHand(CardLinkedList& hand, CardLinkedList& deck, CardLinkedList& discardRiver, CardLinkedList& playerMatches, int drawChoice, int riverIndex) {
    if (drawChoice == 1) { // Draw from deck
        string cardDrawn = deck.drawCard();
        if (!cardDrawn.empty()) {
            hand.addCard(cardDrawn);
            cout << "Drew card from deck: " << cardDrawn << "!" << endl;
            cout << "Your hand: "; hand.print(); cout << endl;

            // Ask the user if they want to lay down a match
            char userInput;
            cout << "2. Can you make a match? Y/N: ";
            cin >> userInput;
            if (tolower(userInput) == 'y') {
                if (!layBestMatch(hand, playerMatches)) {
                    cout << "No valid match to lay down." << endl;
                }
            }
        }
        else {
            cout << "The deck is empty." << endl;
        }
    }
    else if (drawChoice == 2 && riverIndex >= 0) { // Draw from river
        vector<Card*> riverCardsToDraw;
        Card* current = discardRiver.getHead();
        for (int i = 0; i <= riverIndex; i++) {
            if (current) {
                riverCardsToDraw.push_back(current);
                current = current->next;
            }
            else {
                break;
            }
        }

        // Display the river drawing process before attempting any match
        cout << "Drawing cards from river up to index " << riverIndex << ":" << endl;
        for (Card* card : riverCardsToDraw) {
            cout << "Card drawn from river: " << card->value << endl;
            hand.addCard(card->value); // Add each card to hand after displaying
        }

        // Check if a match can be made with the newly drawn cards
        bool canFormMatch = layBestMatch(hand, playerMatches);

        // If no match can be formed, remove drawn cards and draw from deck instead
        if (!canFormMatch) {
            for (Card* card : riverCardsToDraw) {
                hand.removeCard(card->value);
            }

            cout << "The selected river card cannot form a match. Drawing from the deck instead." << endl;
            drawToHand(hand, deck, discardRiver, playerMatches, 1); // Fallback to drawing from the deck
        }
        else {
            // Remove cards from the discard river if a match was made
            for (Card* card : riverCardsToDraw) {
                discardRiver.removeCard(card->value);
            }
            cout << "Your hand: "; hand.print(); cout << endl;
        }
    }
}
void declareWinner(CardLinkedList& player1Matches, CardLinkedList& player1Hand, // declare the winner based on total score
    CardLinkedList& player2Matches, CardLinkedList& player2Hand) {
    int player1Score = totalScore(player1Matches, player1Hand);
    int player2Score = totalScore(player2Matches, player2Hand);

    cout << "\nFinal Scores:" << endl;
    cout << "Player 1's total score: " << player1Score << endl;
    cout << "Player 2's total score: " << player2Score << endl;

    if (player1Score > player2Score) {
        cout << "Player 1 wins!" << endl;
    }
    else if (player2Score > player1Score) {
        cout << "Player 2 wins!" << endl;
    }
    else {
        cout << "It's a tie!" << endl;
    }
}
template <class T> //swap func using template instead of int for shuffling
void swapFunc(T& a, T& b) {
    T temp = a;
    a = b;
    b = temp;
}
void playGame() {
    string deckArray[] = {
        "[AS]", "[2S]", "[3S]", "[4S]", "[5S]", "[6S]", "[7S]", "[8S]", "[9S]", "[10S]", "[JS]", "[QS]", "[KS]",
        "[AC]", "[2C]", "[3C]", "[4C]", "[5C]", "[6C]", "[7C]", "[8C]", "[9C]", "[10C]", "[JC]", "[QC]", "[KC]",
        "[AH]", "[2H]", "[3H]", "[4H]", "[5H]", "[6H]", "[7H]", "[8H]", "[9H]", "[10H]", "[JH]", "[QH]", "[KH]",
        "[AD]", "[2D]", "[3D]", "[4D]", "[5D]", "[6D]", "[7D]", "[8D]", "[9D]", "[10D]", "[JD]", "[QD]", "[KD]"
    };

    CardLinkedList deck, player1Hand, player2Hand, discardRiver, player1Matches, player2Matches;
    bool gameEnded = false;

    cout << "Welcome to the game of Rupee! Ready to start? Y/N: ";
    char input;
    cin >> input;
    if (tolower(input) != 'y') {
        cout << "Game aborted." << endl;
        return;
    }

    cout << "Shuffling deck...\n";
    shuffleDeck(deck, deckArray, 52);
    cout << "Dealing cards to players...\n";
    for (int i = 0; i < 7; i++) {
        player1Hand.addCard(deck.drawCard());
        player2Hand.addCard(deck.drawCard());
    }
    discardRiver.addCard(deck.drawCard());
    cout << "Starting Game...\n\n\n";

    while (!gameEnded) {
        // P1 turn
        cout << "\nP1 Matches: ";
        player1Matches.print();
        cout << "P2 Matches: ";
        player2Matches.print();
        cout << "Discard River: ";
        discardRiver.print();
        cout << "P1 Hand: ";
        player1Hand.print();

        int choice;
        cout << "P1, Step 1 Take a Card:\n1) Draw from Deck\n2) Draw from River\n> ";
        cin >> choice;
        int riverIndex = 0;
        if (choice == 2) {
            cout << "Enter river index to draw (starting from 0): ";
            cin >> riverIndex;
        }
        drawToHand(player1Hand, deck, discardRiver, player1Matches, choice, riverIndex);

        cout << "Checking for P1 matches:" << endl;
        if (!layBestMatch(player1Hand, player1Matches)) {
            cout << "No valid match to lay down." << endl;
        }

        cout << "3. P1 Discard Phase\n";
        discardCard(player1Hand, discardRiver);

        gameEnded = checkGameEnd(player1Hand, deck, true);
        if (gameEnded) break;

        // P2 turn
        cout << "\nP2 Matches: ";
        player2Matches.print();
        cout << "P1 Matches: ";
        player1Matches.print();
        cout << "Discard River: ";
        discardRiver.print();
        cout << "P2 Hand: ";
        player2Hand.print();

        cout << "P2, Step 1 Take a Card:\n1) Draw from Deck\n2) Draw from River\n> ";
        cin >> choice;
        if (choice == 2) {
            cout << "Enter river index to draw (starting from 0): ";
            cin >> riverIndex;
        }
        drawToHand(player2Hand, deck, discardRiver, player2Matches, choice, riverIndex);

        cout << "Checking for P2 matches:" << endl;
        if (!layBestMatch(player2Hand, player2Matches)) {
            cout << "No valid match to lay down." << endl;
        }

        cout << "3. P2 Discard Phase\n";
        discardCard(player2Hand, discardRiver);

        gameEnded = checkGameEnd(player2Hand, deck, true);
    }

    // Final scoring and declare the winner
    declareWinner(player1Matches, player1Hand, player2Matches, player2Hand);
}
