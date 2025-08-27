#include <iostream> //libraries
#include <string>
#include <cstdlib>
#include <ctime>
#include <vector>
using namespace std;

// Struct for a card node in list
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

// linked list class for hands, deck, player matches and discard river modified from DynIntStack and DynIntQueue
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
CardInfo getCardInfo(const string& card); //returns the rank and suit of a card
int getValue(const string& rank); //converts each card to its value sequentially for making runs
int cardPts(const string& card); //returns the point value for each card for tallying points
int totalScore(CardLinkedList& matches, CardLinkedList& hand); //calculates each players end score to determine winner
bool checkGameEnd(CardLinkedList& playerHand, CardLinkedList& deck, bool isDiscard, bool isLayingMatch = false); //makes sure game ends properly with a discard 
bool layBestMatch(CardLinkedList& hand, CardLinkedList& matches); //checks that a player can make a match and lays down the best matches (as many as possible)
void shuffleDeck(CardLinkedList& deck, string cards[], int numCards); //shuffles deck
void discardCard(CardLinkedList& hand, CardLinkedList& discardRiver); //discards players cards to river
void drawCard(CardLinkedList& hand, CardLinkedList& deck, CardLinkedList& discardRiver, CardLinkedList& playerMatches, int drawChoice, int riverIndex = -1); //allows players to draw cards to their hand from either the river or the deck (river position set at -1 to start)
void declareWinner(CardLinkedList& player1Matches, CardLinkedList& player1Hand, CardLinkedList& player2Matches, CardLinkedList& player2Hand); //compares player scores to declare winner at the end
void selectionSort(vector<Card*>& cards);
template <class T> void swapFunc(T& a, T& b);
void play();

int main() {
    play(); //call the full game function
    return 0;
}
//global function definitions
CardInfo getCardInfo(const string& card) { // gets the rank and suit of a card using card info
    CardInfo info;
    string trimmedCard = card.substr(1, card.length() - 2);  // removes braces from card to only look at suit and value
    info.rank = trimmedCard.substr(0, trimmedCard.length() - 1);  // gets sequential rank
    info.suit = trimmedCard.back();  // gets suit
    return info; //returns rank and suit
}
int getValue(const string& rank) { // converts card rank to its sequential value for sequential matches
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
    int rankValue = stoi(cardInfo.rank); // convert string to integer since 2-9  are easily converted as 1 character
    if (rankValue >= 2 && rankValue <= 9) return 5; //2-9 worth 5
    return 0;
}
int totalScore(CardLinkedList& matches, CardLinkedList& hand) { // calculates player's total score when the round ends
    int score = 0;
    Card* current = matches.getHead(); //get the front of the matches
    while (current) {
        score += cardPts(current->value); //add point values of each card in matches
        current = current->next;
    }
    current = hand.getHead(); // get the cards in the player hand
    while (current) {
        score -= cardPts(current->value); //subtract the point values for cards still in the hand
        current = current->next;
    }
    return score; //return the the match points - card values in hand
}
bool checkGameEnd(CardLinkedList& playerHand, CardLinkedList& deck, bool isDiscard, bool isLayingMatch) { //check if deck has been emptied and if it was from discarding
    if (deck.isEmpty()) {
        cout << "The deck is empty. Game over." << endl; //empty deck. end game
        return true;
    }
    if (isDiscard && playerHand.isEmpty()) {
        cout << "Player's hand is empty after discarding. Game over." << endl; //emptied hand after discarding
        return true;
    }
    if (isLayingMatch && playerHand.count() <= 3) {
        return true;  // allows the game to end if after laying the match they have a hand smaller than 3 so they can't just lay down every card and end the game
    }
    return false; //if none of these are true return false to continue on with the game
}
//function to assess the players hand and lay down the best matches
bool layBestMatch(CardLinkedList& hand, CardLinkedList& playerMatches) {
    vector<Card*> cards;
    Card* current = hand.getHead(); //get front of list

    while (current) { //load cards from list into vector to compare matches
        cards.push_back(current);
        current = current->next;
    }
    selectionSort(cards); //sort cards sequentially with selection sort
    vector<Card*> bestSet; //vector to compare the best set (same value)
    vector<Card*> bestRun; //vector to compare the best run(same suit in order)

    // Look for the best set (same rank)
    for (int i = 0; i < cards.size(); i++) { //loop through all cards in vector
        vector<Card*> currentSet = { cards[i] }; //store cards with same value together
        CardInfo card1 = getCardInfo(cards[i]->value); //gets value and suit of current card
        for (int j = i + 1; j < cards.size(); j++) {
            CardInfo card2 = getCardInfo(cards[j]->value); //get value of next
            if (card1.rank == card2.rank) { //compares values to see if they are equal to make a set
                currentSet.push_back(cards[j]); //add cards to current set if they are same value
            }
        }
        if (currentSet.size() >= 3 && currentSet.size() > bestSet.size()) {
            bestSet = currentSet; //replaces the current set with the next larger one if it is the minimum size
        }
    }

    // Look for the best run (sequential within the same suit)
    for (int i = 0; i < cards.size(); i++) { //runs through each card in the vector for potential sequential match
        vector<Card*> currentRun = { cards[i] };
        CardInfo card1 = getCardInfo(cards[i]->value); //gets rank and suit of the cards and stores it
        int nextSequential = getValue(card1.rank); //sets rank of card to be the next expected in order

        for (int j = i + 1; j < cards.size(); j++) {
            CardInfo card2 = getCardInfo(cards[j]->value);
            if (card1.suit == card2.suit && getValue(card2.rank) == nextSequential + 1) { //checks that the next card follows correctly in order
                currentRun.push_back(cards[j]); //add the card to the current match if it fits sequentially
                nextSequential++; //increment to expect next value in order
            }
            else if (card1.suit == card2.suit && getValue(card2.rank) != nextSequential + 1) { //card breaks the sequential order
                break;  // Stop if the sequence is broken
            }
        }

        if (currentRun.size() >= 3 && currentRun.size() > bestRun.size()) {
            bestRun = currentRun; //replace current match with the next longest if possible
        }
    }

    if (bestSet.size() >= 3) { //lay down best numeric match if possible
        cout << "Laying down best set:";
        for (Card* card : bestSet) {
            playerMatches.addCard(card->value);
            cout << " " << card->value;
            hand.removeCard(card->value); //remove matches from hand
        }
        cout << endl;
        return true; //match can be made
    }

    if (bestRun.size() >= 3) { //lay down best sequential match if possible
        cout << "Laying down best run:";
        for (Card* card : bestRun) {
            playerMatches.addCard(card->value);
            cout << " " << card->value;
            hand.removeCard(card->value);
        }
        cout << endl;
        return true; //match can be made
    }
    return false;
}
// deck shuffling
void shuffleDeck(CardLinkedList& deck, string cards[], int numCards) {
    srand(time(0));  // seed with random time 0 to make sure deck is random on each run
    for (int i = 0; i < numCards; i++) {
        int randIndex = rand() % numCards; //get a random index from the card array
        swapFunc(cards[i], cards[randIndex]);  // swap the random cards in the array
    }
    for (int i = 0; i < numCards; i++) {
        deck.addCard(cards[i]);  // add the fully shuffled array to a deck linked list
    }
}
void discardCard(CardLinkedList& hand, CardLinkedList& discardRiver) { //function to discard to river
    if (hand.isEmpty()) {
        cout << "Your hand is empty! You can't discard a card." << endl; // check that hand is not empty before attempting discard
        return;
    }

    int handSize = hand.count(); // Get size of player's hand
    cout << "Your hand: ";
    hand.print();

    int position;

    while (true) { //ask user for a position
        cout << "Enter the position of the card to discard from 0 to " << (handSize - 1) << ": ";
        cin >> position;

        if (position >= 0 && position < handSize) {         // Check that input was valid
            break;  // Exit loop if position chosen was valid
        }
        else {
            cout << "Invalid position. Please choose between 0 and " << (handSize - 1) << "." << endl; //force them to choose valid position
        }
    }

    Card* temp = hand.getHead(); //remove chosen card from hand
    Card* prev = nullptr;

    for (int i = 0; i < position; i++) {
        prev = temp;
        temp = temp->next;
    }
    string cardToDiscard = temp->value; // store card chosen
    if (prev == nullptr) {
        hand.drawCard(); // Draw from head if it’s the first card
    }
    else {
        prev->next = temp->next;
        delete temp;
    }

    discardRiver.addCard(cardToDiscard); // Add card to the discard river
    cout << "You discarded: " << cardToDiscard << endl; //print card discarded
    cout << "Discard River: "; //print full river
    discardRiver.print();
}
//function for drawing cards from the deck and river
void drawCard(CardLinkedList& hand, CardLinkedList& deck, CardLinkedList& discardRiver, CardLinkedList& playerMatches, int drawChoice, int riverIndex) {
    if (drawChoice == 1) { // Draw from deck if they pick option 1
        string cardDrawn = deck.drawCard(); //store card drawn
        if (!cardDrawn.empty()) { //check that a card was drawn (deck is not empty)
            hand.addCard(cardDrawn);
            cout << "Drew card from deck: " << cardDrawn << "!" << endl;
            cout << "Your hand: "; hand.print(); cout << endl; //print player hand with new card added

            // prompt player to lay a match
            char userInput;
            cout << "2. Can you make a match? Y/N: ";
            cin >> userInput;
            if (tolower(userInput) == 'y') {
                if (!layBestMatch(hand, playerMatches)) {
                    cout << "No more matches to lay down." << endl; //if no match is found, tell the user they can't
                }
            }
        }
        else {
            cout << "The deck is empty." << endl;
        }
    }
    else if (drawChoice == 2 && riverIndex >= 0) { // Draw from river
        vector<Card*> riverDraw; //store potential cards from the river in a vector
        Card* current = discardRiver.getHead(); //get the front of the river
        for (int i = 0; i <= riverIndex; i++) {
            if (current) {
                riverDraw.push_back(current);
                current = current->next;
            }
            else {
                break;
            }
        }

        cout << "Drawing cards from river up to index " << riverIndex << ":" << endl; //draw all the card in the river up to the position chosen
        for (Card* card : riverDraw) {
            cout << "Card drawn from river: " << card->value << endl; //display each card picked up
            hand.addCard(card->value); // Add each card to hand after displaying
        }
        // Check if a match can be made with the cards picked up
        bool canMakeMatch = layBestMatch(hand, playerMatches); //check the laying match function to see if they are able

        if (!canMakeMatch) { //if they can't get rid of the cards back to the river and auto draw from the deck
            for (Card* card : riverDraw) {
                hand.removeCard(card->value);
            }

            cout << "The selected river card cannot form a match. Drawing from the deck instead." << endl;
            drawCard(hand, deck, discardRiver, playerMatches, 1); // switches to option 1
        }
        else {
            // if a match can be formed remove them from the river and add them to the hand
            for (Card* card : riverDraw) {
                discardRiver.removeCard(card->value);
            }
            cout << "Your hand: "; hand.print(); cout << endl; //print the new hand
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

    if (player1Score > player2Score) { //if player 1 has higher score, they win
        cout << "Player 1 wins!" << endl;
    }
    else if (player2Score > player1Score) {
        cout << "Player 2 wins!" << endl; //player 2 wins if they have the higher score
    }
    else {
        cout << "It's a tie!" << endl; //otherwise it's a tie
    }
}
void selectionSort(vector<Card*>& cards) {
    int minIndex;
    Card* minValue; // minimum card
    for (int start = 0; start < cards.size() - 1; start++) {
        minIndex = start;
        minValue = cards[start];

        for (int index = start + 1; index < cards.size(); index++) {
            CardInfo minInfo = getCardInfo(minValue->value);
            CardInfo currentInfo = getCardInfo(cards[index]->value);

            // compare suit, then rank
            if (currentInfo.suit < minInfo.suit || (currentInfo.suit == minInfo.suit &&
                getValue(currentInfo.rank) < getValue(minInfo.rank))) {
                minValue = cards[index];
                minIndex = index;
            }
        }
        if (minIndex != start) {
            swapFunc(cards[minIndex], cards[start]);
        }
    }
}
template <class T> //swap func using template instead of int for shuffle
void swapFunc(T& a, T& b) {
    T temp = a;
    a = b;
    b = temp;
}
void play() { //game function
    string deckArray[] = { //initialize deck array
        "[AS]", "[2S]", "[3S]", "[4S]", "[5S]", "[6S]", "[7S]", "[8S]", "[9S]", "[10S]", "[JS]", "[QS]", "[KS]",
        "[AC]", "[2C]", "[3C]", "[4C]", "[5C]", "[6C]", "[7C]", "[8C]", "[9C]", "[10C]", "[JC]", "[QC]", "[KC]",
        "[AH]", "[2H]", "[3H]", "[4H]", "[5H]", "[6H]", "[7H]", "[8H]", "[9H]", "[10H]", "[JH]", "[QH]", "[KH]",
        "[AD]", "[2D]", "[3D]", "[4D]", "[5D]", "[6D]", "[7D]", "[8D]", "[9D]", "[10D]", "[JD]", "[QD]", "[KD]"
    };

    CardLinkedList deck, player1Hand, player2Hand, discardRiver, player1Matches, player2Matches; //create list for deck, hands, river and storing matches
    bool gameEnded = false; //will return true once hand is emptied on a discard, or deck empties

    cout << "Welcome to the game of Rupee! Ready to start? Y/N: "; //ask user to start
    char input;
    cin >> input;
    if (tolower(input) != 'y') {
        cout << "Game aborted." << endl; //if they say no, end the game
        return;
    }

    cout << "Shuffling deck...\n"; //shuffle deck
    shuffleDeck(deck, deckArray, 52);
    cout << "Dealing cards to players...\n";
    for (int i = 0; i < 7; i++) { //deal 7 cards to each player
        player1Hand.addCard(deck.drawCard());
        player2Hand.addCard(deck.drawCard());
    }
    discardRiver.addCard(deck.drawCard()); //put next card in the deck in the river before starting
    cout << "Starting Game...\n\n\n"; //make room before game starts

    while (!gameEnded) {
        // P1 turn
        cout << "\nP1 Matches: "; //print p1 hand, both players matches and the river
        player1Matches.print();
        cout << "P2 Matches: ";
        player2Matches.print();
        cout << "Discard River: ";
        discardRiver.print();
        cout << "P1 Hand: ";
        player1Hand.print();

        int choice;
        cout << "1. P1, Take a Card:\n1) Draw from Deck\n2) Draw from River\n> "; //step 1. ask to take a card from deck or river
        cin >> choice;
        int riverIndex = 0; //initialize river position to start at 0
        if (choice == 2) { //wants to pick up river cards
            cout << "Enter river index to draw (starting from 0): ";
            cin >> riverIndex;
        }
        drawCard(player1Hand, deck, discardRiver, player1Matches, choice, riverIndex); //call draw from river

        cout << "Checking for P1 matches:" << endl;
        if (!layBestMatch(player1Hand, player1Matches)) { //no matches found
            cout << "No more matches to lay down." << endl; //tell user they can't make a match
        }

        cout << "3. P1, Choose a card to discard:\n"; //3. allow player 1 to discard
        discardCard(player1Hand, discardRiver);

        gameEnded = checkGameEnd(player1Hand, deck, true); //check if game ends after each turn
        if (gameEnded) break; //end loop when game ends

        // flip display for player 2 turn
        cout << "\nP2 Matches: ";  //print both matches, player 2 hand and river
        player2Matches.print();
        cout << "P1 Matches: ";
        player1Matches.print();
        cout << "Discard River: ";
        discardRiver.print();
        cout << "P2 Hand: ";
        player2Hand.print();

        cout << "1. P2, Take a Card:\n1) Draw from Deck\n2) Draw from River\n> ";
        cin >> choice;
        if (choice == 2) {
            cout << "Enter river index to draw (starting from 0): ";
            cin >> riverIndex; //choose position to pick up from river
        }
        drawCard(player2Hand, deck, discardRiver, player2Matches, choice, riverIndex); //attempt to draw river cards to hand

        cout << "Checking for P2 matches:" << endl;
        if (!layBestMatch(player2Hand, player2Matches)) { //if the player can't make matches from the river stop them.
            cout << "No more matches to lay down." << endl; // no matches to lay
        }
        cout << "3. P2, Choose a card to discard.\n";
        discardCard(player2Hand, discardRiver);

        gameEnded = checkGameEnd(player2Hand, deck, true); //check for a proper end after player 2's turn
    }
    // tally up score and declare a winner once the game loop ends
    declareWinner(player1Matches, player1Hand, player2Matches, player2Hand);
}
