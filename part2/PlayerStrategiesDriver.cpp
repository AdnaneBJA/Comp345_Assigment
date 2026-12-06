#include "GameEngine.h"
#include "PlayerStrategies.h"
#include "Orders.h"

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <filesystem>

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

// Name of the strategy a player uses right now
string strategyName(Player* p) {
    PlayerStrategy* s = p->getStrategy();
    if (dynamic_cast<HumanPlayerStrategy*>(s) != NULL) {
        return "Human";
    }
    if (dynamic_cast<AggressivePlayerStrategy*>(s) != NULL) {
        return "Aggressive";
    }
    if (dynamic_cast<BenevolentPlayerStrategy*>(s) != NULL) {
        return "Benevolent";
    }
    if (dynamic_cast<NeutralPlayerStrategy*>(s) != NULL) {
        return "Neutral";
    }
    if (dynamic_cast<CheaterPlayerStrategy*>(s) != NULL) {
        return "Cheater";
    }
    return "none";
}

// The player with this name, NULL if the player is not in the game anymore
Player* playerNamed(GameEngine& engine, string name) {
    vector<Player*> players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (players[i]->getName() == name) {
            return players[i];
        }
    }
    return NULL;
}

// Prints every player with its strategy and territories
void showStrategies(GameEngine& engine) {
    vector<Player*> players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        cout << "  " << players[i]->getName() << " (" << strategyName(players[i]) << "):";
        vector<Territory*> owned = players[i]->getTerritories();
        for (int j = 0; j < static_cast<int>(owned.size()); j++) {
            cout << " " << owned[j]->getName() << "(" << owned[j]->getArmies() << ")";
        }
        cout << endl;
    }
    cout << endl;
}

// Deletes the strategies of the players still in the game, the players do not delete them
void deleteStrategies(GameEngine& engine) {
    vector<Player*> players = *engine.getPlayers();
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        delete players[i]->getStrategy();
        players[i]->setStrategy(NULL);
    }
}

// Demo of the Human, Benevolent and Neutral strategies, and of a strategy change during play
void testHumanBenevolentNeutral() {
    cout << endl << "----- Human, Benevolent and Neutral strategies -----" << endl << endl;

    GameEngine engine;
    if (!engine.loadMap("maps/canada.map") || !engine.validateMap()) {
        cout << "Could not load maps/canada.map" << endl;
        return;
    }
    engine.addPlayer("Hugo");
    engine.addPlayer("Ben");
    engine.addPlayer("Neil");
    engine.addPlayer("Ari");
    if (!engine.gameStart()) {
        return;
    }

    // Different players get different strategies
    playerNamed(engine, "Hugo")->setStrategy(new HumanPlayerStrategy(playerNamed(engine, "Hugo")));
    playerNamed(engine, "Ben")->setStrategy(new BenevolentPlayerStrategy(playerNamed(engine, "Ben")));
    playerNamed(engine, "Neil")->setStrategy(new NeutralPlayerStrategy(playerNamed(engine, "Neil")));
    playerNamed(engine, "Ari")->setStrategy(new AggressivePlayerStrategy(playerNamed(engine, "Ari")));
    cout << "Start" << endl;
    showStrategies(engine);

    // Human decides from the console, the computer players decide on their own
    cout << "--- Turn 1, Hugo (Human) types his orders, the others play automatically" << endl;
    playTurn(engine);
    cout << endl << "After turn 1, Ben (Benevolent) reinforced his weakest territories and attacked no one" << endl;
    showStrategies(engine);

    // A Neutral player that is attacked becomes Aggressive
    Player* neil = playerNamed(engine, "Neil");
    if (neil != NULL && strategyName(neil) != "Neutral") {
        cout << "--- Neil was attacked during turn 1, so he is already " << strategyName(neil) << endl << endl;
    }
    else if (neil != NULL) {
        cout << "--- Neil is " << strategyName(neil) << ", one of his territories is bombed" << endl;
        vector<Territory*> owned = neil->getTerritories();
        for (int i = 0; i < static_cast<int>(owned.size()); i++) {
            vector<Territory*> near = owned[i]->getNeighbors();
            Territory* from = NULL;
            for (int j = 0; j < static_cast<int>(near.size()) && from == NULL; j++) {
                if (near[j]->getPlayer() != neil && near[j]->getPlayer() != NULL) {
                    from = near[j];
                }
            }
            if (from != NULL) {
                Bomb bomb(from->getPlayer(), owned[i]);
                bomb.execute();
                cout << bomb << endl;
                break;
            }
        }
        cout << "Neil is now " << strategyName(neil) << endl << endl;
    }

    // The strategy changes during play, the human player becomes Benevolent
    Player* hugo = playerNamed(engine, "Hugo");
    if (hugo != NULL) {
        delete hugo->getStrategy();
        hugo->setStrategy(new BenevolentPlayerStrategy(hugo));
        cout << "Hugo switches from Human to Benevolent and now plays automatically" << endl;
    }

    cout << "--- Turn 2" << endl;
    engine.reinforcementPhase();
    playTurn(engine);
    cout << endl << "After turn 2" << endl;
    showStrategies(engine);

    deleteStrategies(engine);
}

// Entry point
int main() {
#ifdef PART2_DIR
    // run from part2/ so maps/canada.map is found
    filesystem::current_path(PART2_DIR);
#endif
    testPlayerStrategies();
    testHumanBenevolentNeutral();
    Order::cleanup();
    return 0;
}