#include "GameEngine.h"
#include "PlayerStrategies.h"
#include "Orders.h"

#include <iostream>
#include <cstdlib>
#include <ctime>

using namespace std;

// Print how many territories and armies each player has
void showPlayers(GameEngine& engine) {
    vector<Player*> players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        vector<Territory*> owned = players[i]->getTerritories();
        int armies = 0;
        for (int j = 0; j < static_cast<int>(owned.size()); j++) {
            armies += owned[j]->getArmies();
        }
        cout << "  " << players[i]->getName() << " owns " << owned.size()
            << " territories with " << armies << " armies" << endl;
    }
    cout << endl;
}

// True if the player currently uses the Cheater strategy
bool isCheater(Player* p) {
    return dynamic_cast<CheaterPlayerStrategy*>(p->getStrategy()) != NULL;
}

// One turn, every player issues orders through its strategy, then the engine executes them
// Cheaters take territories right away, so they go first and the others plan on the new map
void playTurn(GameEngine& engine) {
    vector<Player*> players = *engine.getPlayers();
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < static_cast<int>(players.size()); i++) {
            if (isCheater(players[i]) == (pass == 0)) {
                players[i]->getStrategy()->issueOrder("", engine);
                cout << "  " << players[i]->getName() << "'s orders" << endl << *players[i]->getOrders();
            }
        }
    }
    engine.transition(GameEngine::State::ExecuteOrders);
    engine.executeOrdersPhase();
}

// Demo of the Aggressive and Cheater strategies
void testPlayerStrategies() {
    srand(static_cast<unsigned int>(time(NULL)));
    cout << "----- Aggressive and Cheater strategies -----" << endl << endl;

    GameEngine engine;
    if (!engine.loadMap("maps/canada.map") || !engine.validateMap()) {
        cout << "Could not load maps/canada.map" << endl;
        return;
    }
    engine.addPlayer("Alice");
    engine.addPlayer("Bob");
    engine.addPlayer("Charlie");
    if (!engine.gameStart()) {
        return;
    }

    // Each player gets a strategy
    vector<Player*> players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (players[i]->getName() == "Bob") {
            players[i]->setStrategy(new CheaterPlayerStrategy(players[i]));
            cout << "Bob is a Cheater" << endl;
        }
        else {
            players[i]->setStrategy(new AggressivePlayerStrategy(players[i]));
            cout << players[i]->getName() << " is Aggressive" << endl;
        }
    }
    cout << endl << "Start" << endl;
    showPlayers(engine);

    cout << "--- Turn 1" << endl;
    playTurn(engine);
    cout << endl << "After turn 1" << endl;
    showPlayers(engine);

    // The strategy can change during the game, fresh list since eliminated players are deleted
    // Every player still in the game swaps, a Cheater becomes Aggressive and the others become Cheaters
    players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (isCheater(players[i])) {
            players[i]->setStrategy(new AggressivePlayerStrategy(players[i]));
            cout << players[i]->getName() << " switches from Cheater to Aggressive" << endl;
        }
        else {
            players[i]->setStrategy(new CheaterPlayerStrategy(players[i]));
            cout << players[i]->getName() << " switches from Aggressive to Cheater" << endl;
        }
    }
    cout << endl;

    cout << "--- Turn 2" << endl;
    engine.reinforcementPhase();
    playTurn(engine);
    cout << endl << "After turn 2" << endl;
    showPlayers(engine);
}

// Entry point
int main() {
    testPlayerStrategies();
    Order::cleanup();
    return 0;
}