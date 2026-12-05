#include "PlayerStrategies.h"
#include "GameEngine.h"
#include "Orders.h"
#include "Cards.h"

#include <algorithm>

using namespace std;

// Helpers shared by the strategies

// Own territory with this name, NULL if the player does not own it
static Territory* findOwn(Player* p, string name) {
	vector<Territory*> owned = p->getTerritories();
	for (int i = 0; i < static_cast<int>(owned.size()); i++) {
		if (owned[i]->getName() == name) {
			return owned[i];
		}
	}
	return NULL;
}

// Neighbours of t owned by an enemy of p
static vector<Territory*> enemiesNear(Player* p, Territory* t) {
	vector<Territory*> found;
	if (t == NULL) {
		return found;
	}
	vector<Territory*> near = t->getNeighbors();
	for (int i = 0; i < static_cast<int>(near.size()); i++) {
		if (near[i]->getPlayer() != p) {
			found.push_back(near[i]);
		}
	}
	return found;
}

// Neighbours of t owned by p
static vector<Territory*> ownNear(Player* p, Territory* t) {
	vector<Territory*> found;
	if (t == NULL) {
		return found;
	}
	vector<Territory*> near = t->getNeighbors();
	for (int i = 0; i < static_cast<int>(near.size()); i++) {
		if (near[i]->getPlayer() == p) {
			found.push_back(near[i]);
		}
	}
	return found;
}

// Every enemy territory next to one of p's territories, each one once
static vector<Territory*> allEnemies(Player* p) {
	vector<Territory*> found;
	vector<Territory*> owned = p->getTerritories();
	for (int i = 0; i < static_cast<int>(owned.size()); i++) {
		vector<Territory*> near = enemiesNear(p, owned[i]);
		for (int j = 0; j < static_cast<int>(near.size()); j++) {
			if (find(found.begin(), found.end(), near[j]) == found.end()) {
				found.push_back(near[j]);
			}
		}
	}
	return found;
}

// Sort order, most armies first
static bool strongerFirst(Territory* a, Territory* b) {
	return a->getArmies() > b->getArmies();
}

// Sort order, fewest armies first
static bool weakerFirst(Territory* a, Territory* b) {
	return a->getArmies() < b->getArmies();
}


// PlayerStrategy

// Default constructor, no player yet
PlayerStrategy::PlayerStrategy()
	: p(NULL)
	{}

// Constructor, the strategy points to its player and does not own it
PlayerStrategy::PlayerStrategy(Player* p)
	: p(p)
	{}

// Copy constructor, same player
PlayerStrategy::PlayerStrategy(const PlayerStrategy &ps)
	: p(ps.p)
	{}

// Destructor, the player is not deleted, the game owns it
PlayerStrategy::~PlayerStrategy(){
	p = NULL;
}

// Assignment operator, same player
PlayerStrategy& PlayerStrategy::operator=(const PlayerStrategy& ps){

	if(this != &ps){
		p = ps.p;
	}
	return *this;
}

// Print the player of the strategy
std::ostream& operator<<(std::ostream& out, const PlayerStrategy& ps){

	if (ps.p == NULL) {
		out << "The strategy has no player" << std::endl;
	}
	else {
		out << "The player of this strategy is: " << ps.p->getName() << std::endl;
	}
	return out;
}

// Setter player
void PlayerStrategy::setPlayerOfStrategy(Player* newPlayer){
	this->p = newPlayer;
}

// Getter player
Player* PlayerStrategy::getPlayerOfStrategy(){
	return p;
}


// AggressivePlayerStrategy

// Default constructor
AggressivePlayerStrategy::AggressivePlayerStrategy() : PlayerStrategy() {
}

// Constructor
AggressivePlayerStrategy::AggressivePlayerStrategy(Player* p) : PlayerStrategy(p) {
}

// Copy constructor
AggressivePlayerStrategy::AggressivePlayerStrategy(const AggressivePlayerStrategy& other) : PlayerStrategy(other) {
}

// Destructor
AggressivePlayerStrategy::~AggressivePlayerStrategy() {
}

// Assignment operator
AggressivePlayerStrategy& AggressivePlayerStrategy::operator=(const AggressivePlayerStrategy& other) {
	if (this != &other) {
		PlayerStrategy::operator=(other);
	}
	return *this;
}

// Print
ostream& operator<<(ostream& out, const AggressivePlayerStrategy& s) {
	out << "Aggressive strategy, ";
	const PlayerStrategy& base = s;
	out << base;
	return out;
}

// Own territories, strongest first
vector<Territory*> AggressivePlayerStrategy::toDefend() {
	vector<Territory*> owned = getPlayerOfStrategy()->getTerritories();
	sort(owned.begin(), owned.end(), strongerFirst);
	return owned;
}

// Enemy territories next to the player, weakest first
vector<Territory*> AggressivePlayerStrategy::toAttack() {
	vector<Territory*> targets = allEnemies(getPlayerOfStrategy());
	sort(targets.begin(), targets.end(), weakerFirst);
	return targets;
}

// Enemy neighbours of one of the player's territories, weakest first
vector<Territory*> AggressivePlayerStrategy::toAttack(string terr) {
	Player* p = getPlayerOfStrategy();
	vector<Territory*> targets = enemiesNear(p, findOwn(p, terr));
	sort(targets.begin(), targets.end(), weakerFirst);
	return targets;
}

// Own neighbours of one of the player's territories, strongest first
vector<Territory*> AggressivePlayerStrategy::toDefend(string terr) {
	Player* p = getPlayerOfStrategy();
	vector<Territory*> owned = ownNear(p, findOwn(p, terr));
	sort(owned.begin(), owned.end(), strongerFirst);
	return owned;
}

// Territory with the most armies, NULL if the player owns none
Territory* AggressivePlayerStrategy::strongest() {
	vector<Territory*> owned = toDefend();
	if (owned.empty()) {
		return NULL;
	}
	return owned[0];
}

// Deploy everything on the strongest territory, then attack every enemy next to it,
// or move toward the front if it has no enemy neighbour, then play a bomb card if it has one
void AggressivePlayerStrategy::issueOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	Territory* home = strongest();
	if (p == NULL || home == NULL) {
		return;
	}

	// Whole pool on the strongest territory
	int pool = engine.getReinforcementPool(p);
	if (pool > 0) {
		p->getOrders()->addOrder(new Deploy(p, pool, home));
		engine.setReinforcementPool(p, 0);
	}
	else {
		pool = 0;
	}
	int total = home->getArmies() + pool;

	// Attack every enemy neighbour, armies split evenly
	vector<Territory*> enemies = toAttack(home->getName());
	if (!enemies.empty() && total > 0) {
		int count = static_cast<int>(enemies.size());
		for (int i = 0; i < count; i++) {
			int n = total / count;
			if (i < total % count) {
				n++;
			}
			if (n > 0) {
				p->getOrders()->addOrder(new Advance(p, n, home, enemies[i]));
			}
		}
	}
	// No enemy next to it, move everything to an own neighbour that borders an enemy
	else if (total > 0) {
		vector<Territory*> friends = ownNear(p, home);
		for (int i = 0; i < static_cast<int>(friends.size()); i++) {
			if (!enemiesNear(p, friends[i]).empty()) {
				p->getOrders()->addOrder(new Advance(p, total, home, friends[i]));
				break;
			}
		}
	}

	// Bomb the strongest enemy next to the player
	vector<Territory*> targets = toAttack();
	if (!targets.empty() && p->spendCard(CardType::Bomb, engine.getDeck())) {
		p->getOrders()->addOrder(new Bomb(p, targets.back()));
	}
}


// CheaterPlayerStrategy

// Default constructor
CheaterPlayerStrategy::CheaterPlayerStrategy() : PlayerStrategy() {
}

// Constructor
CheaterPlayerStrategy::CheaterPlayerStrategy(Player* p) : PlayerStrategy(p) {
}

// Copy constructor
CheaterPlayerStrategy::CheaterPlayerStrategy(const CheaterPlayerStrategy& other) : PlayerStrategy(other) {
}

// Destructor
CheaterPlayerStrategy::~CheaterPlayerStrategy() {
}

// Assignment operator
CheaterPlayerStrategy& CheaterPlayerStrategy::operator=(const CheaterPlayerStrategy& other) {
	if (this != &other) {
		PlayerStrategy::operator=(other);
	}
	return *this;
}

// Print
ostream& operator<<(ostream& out, const CheaterPlayerStrategy& s) {
	out << "Cheater strategy, ";
	const PlayerStrategy& base = s;
	out << base;
	return out;
}

// All own territories
vector<Territory*> CheaterPlayerStrategy::toDefend() {
	return getPlayerOfStrategy()->getTerritories();
}

// Every enemy territory next to the player, these are the ones it takes
vector<Territory*> CheaterPlayerStrategy::toAttack() {
	return allEnemies(getPlayerOfStrategy());
}

// Enemy neighbours of one of the player's territories
vector<Territory*> CheaterPlayerStrategy::toAttack(string terr) {
	Player* p = getPlayerOfStrategy();
	return enemiesNear(p, findOwn(p, terr));
}

// Own neighbours of one of the player's territories
vector<Territory*> CheaterPlayerStrategy::toDefend(string terr) {
	Player* p = getPlayerOfStrategy();
	return ownNear(p, findOwn(p, terr));
}

// Takes every enemy territory next to its own, no orders and no battle
// The targets are listed before taking them, so new neighbours wait for the next turn
void CheaterPlayerStrategy::issueOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	if (p == NULL) {
		return;
	}
	vector<Territory*> targets = toAttack();
	for (int i = 0; i < static_cast<int>(targets.size()); i++) {
		Player* old = targets[i]->getPlayer();
		if (old != NULL) {
			old->removeTerritory(targets[i]);
		}
		p->addTerritory(targets[i]);
	}
	cout << p->getName() << " cheats and takes " << targets.size() << " territories" << endl;
}
