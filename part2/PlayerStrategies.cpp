#include "PlayerStrategies.h"
#include "GameEngine.h"
#include "Orders.h"
#include "Cards.h"

#include <algorithm>
#include <limits>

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

// New strategy of the same kind for another player, used when a player is copied
PlayerStrategy* PlayerStrategy::copyFor(const PlayerStrategy* s, Player* owner) {
	if (dynamic_cast<const HumanPlayerStrategy*>(s) != NULL) {
		return new HumanPlayerStrategy(owner);
	}
	if (dynamic_cast<const AggressivePlayerStrategy*>(s) != NULL) {
		return new AggressivePlayerStrategy(owner);
	}
	if (dynamic_cast<const BenevolentPlayerStrategy*>(s) != NULL) {
		return new BenevolentPlayerStrategy(owner);
	}
	if (dynamic_cast<const NeutralPlayerStrategy*>(s) != NULL) {
		return new NeutralPlayerStrategy(owner);
	}
	if (dynamic_cast<const CheaterPlayerStrategy*>(s) != NULL) {
		return new CheaterPlayerStrategy(owner);
	}
	return NULL;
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


// Helpers for the human player

// Prints a question and reads one word, false if the input has ended
static bool askWord(string question, string& answer) {
	cout << question;
	if (!(cin >> answer)) {
		return false;
	}
	return true;
}

// Prints a question and reads a number, asks again if the answer is not a number,
// false if the input has ended
static bool askNumber(string question, int& answer) {
	cout << question;
	while (!(cin >> answer)) {
		if (cin.eof()) {
			return false;
		}
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "please enter a number: ";
	}
	return true;
}

// Territory with this name in a list, NULL if it is not in the list
static Territory* findIn(const vector<Territory*>& list, string name) {
	for (int i = 0; i < static_cast<int>(list.size()); i++) {
		if (list[i]->getName() == name) {
			return list[i];
		}
	}
	return NULL;
}


// HumanPlayerStrategy

// Default constructor
HumanPlayerStrategy::HumanPlayerStrategy() : PlayerStrategy() {
}

// Constructor
HumanPlayerStrategy::HumanPlayerStrategy(Player* p) : PlayerStrategy(p) {
}

// Copy constructor
HumanPlayerStrategy::HumanPlayerStrategy(const HumanPlayerStrategy& other) : PlayerStrategy(other) {
}

// Destructor
HumanPlayerStrategy::~HumanPlayerStrategy() {
}

// Assignment operator
HumanPlayerStrategy& HumanPlayerStrategy::operator=(const HumanPlayerStrategy& other) {
	if (this != &other) {
		PlayerStrategy::operator=(other);
	}
	return *this;
}

// Print
ostream& operator<<(ostream& out, const HumanPlayerStrategy& s) {
	out << "Human strategy, ";
	const PlayerStrategy& base = s;
	out << base;
	return out;
}

// All own territories, the user picks which ones to defend
vector<Territory*> HumanPlayerStrategy::toDefend() {
	return getPlayerOfStrategy()->getTerritories();
}

// Every enemy territory next to the player, the user picks which ones to attack
vector<Territory*> HumanPlayerStrategy::toAttack() {
	return allEnemies(getPlayerOfStrategy());
}

// Enemy neighbours of one of the player's territories
vector<Territory*> HumanPlayerStrategy::toAttack(string terr) {
	Player* p = getPlayerOfStrategy();
	return enemiesNear(p, findOwn(p, terr));
}

// Own neighbours of one of the player's territories
vector<Territory*> HumanPlayerStrategy::toDefend(string terr) {
	Player* p = getPlayerOfStrategy();
	return ownNear(p, findOwn(p, terr));
}

// With an order type, creates that one order from the user's answers.
// With an empty order type, asks the user for orders until "commit"; the
// reinforcement pool must be empty before any order other than deploy.
void HumanPlayerStrategy::issueOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	if (p == NULL) {
		return;
	}
	if (orderType != "") {
		issueOneOrder(orderType, engine);
		return;
	}

	cout << p->getName() << " is a human player" << endl;
	while (true) {
		cout << "reinforcements left: " << engine.getReinforcementPool(p) << endl;
		cout << "current hand: " << *p->getHand() << endl;
		string choice;
		if (!askWord("enter order (deploy, advance, bomb, blockade, airlift, negotiate) or commit: ", choice)) {
			return;
		}
		if (choice == "commit") {
			return;
		}
		if (engine.getReinforcementPool(p) > 0 && choice != "deploy") {
			cout << "please deploy all available armies before entering another order" << endl;
			continue;
		}
		if (!issueOneOrder(choice, engine)) {
			return;
		}
	}
}

// Asks the user for the details of one order and adds it to the player's list.
// Wrong answers create no order. Cards are only spent when the order is created.
// Returns false only when the input has ended.
bool HumanPlayerStrategy::issueOneOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	vector<Territory*> owned = toDefend();
	vector<Territory*> enemies = toAttack();
	string source;
	string target;
	int armies = 0;

	if (orderType == "deploy") {
		int pool = engine.getReinforcementPool(p);
		Player::printTerritories(owned);
		if (!askWord("territory to deploy to: ", target) || !askNumber("armies to deploy (1 to " + to_string(pool) + "): ", armies)) {
			return false;
		}
		Territory* t = findIn(owned, target);
		if (t == NULL) {
			cout << target << " is not one of your territories, no order created" << endl;
		}
		else if (armies < 1 || armies > pool) {
			cout << "you can deploy 1 to " << pool << " armies, no order created" << endl;
		}
		else {
			p->getOrders()->addOrder(new Deploy(p, armies, t));
			engine.setReinforcementPool(p, pool - armies);
			cout << "deploy order created" << endl;
		}
	}
	else if (orderType == "advance") {
		Player::printTerritories(owned);
		if (!askWord("territory to move armies from: ", source)) {
			return false;
		}
		Territory* from = findIn(owned, source);
		if (from == NULL) {
			cout << source << " is not one of your territories, no order created" << endl;
			return true;
		}
		cout << "your neighbours (defend):" << endl;
		Player::printTerritories(toDefend(source));
		cout << "enemy neighbours (attack):" << endl;
		Player::printTerritories(toAttack(source));
		if (!askWord("territory to move to: ", target) || !askNumber("armies to move: ", armies)) {
			return false;
		}
		Territory* to = findIn(from->getNeighbors(), target);
		if (to == NULL) {
			cout << target << " is not next to " << source << ", no order created" << endl;
		}
		else if (armies < 1) {
			cout << "you must move at least 1 army, no order created" << endl;
		}
		else {
			p->getOrders()->addOrder(new Advance(p, armies, from, to));
			cout << "advance order created" << endl;
		}
	}
	else if (orderType == "bomb") {
		Player::printTerritories(enemies);
		if (!askWord("enemy territory to bomb: ", target)) {
			return false;
		}
		Territory* t = findIn(enemies, target);
		if (t == NULL) {
			cout << target << " is not an enemy territory next to you, no order created" << endl;
		}
		else if (!p->spendCard(CardType::Bomb, engine.getDeck())) {
			cout << "you have no bomb card" << endl;
		}
		else {
			p->getOrders()->addOrder(new Bomb(p, t));
			cout << "bomb order created" << endl;
		}
	}
	else if (orderType == "blockade") {
		Player::printTerritories(owned);
		if (!askWord("territory to blockade: ", target)) {
			return false;
		}
		Territory* t = findIn(owned, target);
		if (t == NULL) {
			cout << target << " is not one of your territories, no order created" << endl;
		}
		else if (!p->spendCard(CardType::Blockade, engine.getDeck())) {
			cout << "you have no blockade card" << endl;
		}
		else {
			p->getOrders()->addOrder(new Blockade(p, t));
			cout << "blockade order created" << endl;
		}
	}
	else if (orderType == "airlift") {
		Player::printTerritories(owned);
		if (!askWord("territory to airlift from: ", source) || !askWord("territory to airlift to: ", target)
			|| !askNumber("armies to airlift: ", armies)) {
			return false;
		}
		Territory* from = findIn(owned, source);
		Territory* to = findIn(owned, target);
		if (from == NULL || to == NULL) {
			cout << "both territories must be yours, no order created" << endl;
		}
		else if (armies < 1) {
			cout << "you must move at least 1 army, no order created" << endl;
		}
		else if (!p->spendCard(CardType::Airlift, engine.getDeck())) {
			cout << "you have no airlift card" << endl;
		}
		else {
			p->getOrders()->addOrder(new Airlift(p, armies, from, to));
			cout << "airlift order created" << endl;
		}
	}
	else if (orderType == "negotiate") {
		if (!askWord("player to negotiate with: ", target)) {
			return false;
		}
		Player* other = p->findPlayer(target);
		if (other == NULL || other == p) {
			cout << target << " is not another player of the game, no order created" << endl;
		}
		else if (!p->spendCard(CardType::Diplomacy, engine.getDeck())) {
			cout << "you have no diplomacy card" << endl;
		}
		else {
			p->getOrders()->addOrder(new Negotiate(p, other));
			cout << "negotiate order created" << endl;
		}
	}
	else {
		cout << "unknown order type: " << orderType << endl;
	}
	return true;
}


// BenevolentPlayerStrategy

// Default constructor
BenevolentPlayerStrategy::BenevolentPlayerStrategy() : PlayerStrategy() {
}

// Constructor
BenevolentPlayerStrategy::BenevolentPlayerStrategy(Player* p) : PlayerStrategy(p) {
}

// Copy constructor
BenevolentPlayerStrategy::BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other) : PlayerStrategy(other) {
}

// Destructor
BenevolentPlayerStrategy::~BenevolentPlayerStrategy() {
}

// Assignment operator
BenevolentPlayerStrategy& BenevolentPlayerStrategy::operator=(const BenevolentPlayerStrategy& other) {
	if (this != &other) {
		PlayerStrategy::operator=(other);
	}
	return *this;
}

// Print
ostream& operator<<(ostream& out, const BenevolentPlayerStrategy& s) {
	out << "Benevolent strategy, ";
	const PlayerStrategy& base = s;
	out << base;
	return out;
}

// Own territories, weakest first
vector<Territory*> BenevolentPlayerStrategy::toDefend() {
	vector<Territory*> owned = getPlayerOfStrategy()->getTerritories();
	sort(owned.begin(), owned.end(), weakerFirst);
	return owned;
}

// Nothing, a benevolent player never attacks
vector<Territory*> BenevolentPlayerStrategy::toAttack() {
	return vector<Territory*>();
}

// Nothing, a benevolent player never attacks
vector<Territory*> BenevolentPlayerStrategy::toAttack(string terr) {
	return vector<Territory*>();
}

// Own neighbours of one of the player's territories, weakest first
vector<Territory*> BenevolentPlayerStrategy::toDefend(string terr) {
	Player* p = getPlayerOfStrategy();
	vector<Territory*> owned = ownNear(p, findOwn(p, terr));
	sort(owned.begin(), owned.end(), weakerFirst);
	return owned;
}

// Deploys the pool one army at a time on the weakest territory, then moves armies
// from strong own neighbours to the weak territories. With an airlift card it
// moves armies from its strongest to its weakest territory, with a diplomacy card
// it negotiates with a neighbouring enemy. It never attacks.
void BenevolentPlayerStrategy::issueOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	if (p == NULL) {
		return;
	}
	vector<Territory*> owned = toDefend();
	if (owned.empty()) {
		return;
	}
	int count = static_cast<int>(owned.size());

	// armies each territory will have once the orders are executed
	vector<int> planned;
	for (int i = 0; i < count; i++) {
		planned.push_back(owned[i]->getArmies());
	}

	// Deploy, each army goes to the currently weakest territory
	int pool = engine.getReinforcementPool(p);
	vector<int> deployed(count, 0);
	for (int a = 0; a < pool; a++) {
		int weakest = 0;
		for (int i = 1; i < count; i++) {
			if (planned[i] < planned[weakest]) {
				weakest = i;
			}
		}
		planned[weakest]++;
		deployed[weakest]++;
	}
	for (int i = 0; i < count; i++) {
		if (deployed[i] > 0) {
			p->getOrders()->addOrder(new Deploy(p, deployed[i], owned[i]));
		}
	}
	if (pool > 0) {
		engine.setReinforcementPool(p, 0);
	}

	// Advance, weakest territories first, each one gets half the difference from its
	// strongest own neighbour. A territory that receives armies does not give any.
	vector<bool> received(count, false);
	vector<int> order;
	for (int i = 0; i < count; i++) {
		order.push_back(i);
	}
	for (int a = 0; a < count; a++) {
		for (int b = a + 1; b < count; b++) {
			if (planned[order[b]] < planned[order[a]]) {
				swap(order[a], order[b]);
			}
		}
	}
	for (int k = 0; k < count; k++) {
		int weak = order[k];
		vector<Territory*> friends = ownNear(p, owned[weak]);
		int strong = -1;
		for (int j = 0; j < static_cast<int>(friends.size()); j++) {
			int idx = static_cast<int>(find(owned.begin(), owned.end(), friends[j]) - owned.begin());
			if (idx < count && !received[idx] && (strong == -1 || planned[idx] > planned[strong])) {
				strong = idx;
			}
		}
		if (strong == -1) {
			continue;
		}
		int moving = (planned[strong] - planned[weak]) / 2;
		if (moving > 0) {
			p->getOrders()->addOrder(new Advance(p, moving, owned[strong], owned[weak]));
			planned[strong] -= moving;
			planned[weak] += moving;
			received[weak] = true;
		}
	}

	// Airlift, from the strongest territory to the weakest one
	if (count >= 2) {
		int strong = 0;
		int weak = 0;
		for (int i = 1; i < count; i++) {
			if (planned[i] > planned[strong]) {
				strong = i;
			}
			if (planned[i] < planned[weak]) {
				weak = i;
			}
		}
		int moving = (planned[strong] - planned[weak]) / 2;
		if (moving > 0 && p->spendCard(CardType::Airlift, engine.getDeck())) {
			p->getOrders()->addOrder(new Airlift(p, moving, owned[strong], owned[weak]));
			planned[strong] -= moving;
			planned[weak] += moving;
		}
	}

	// Negotiate with the owner of an enemy territory next to the player, a neutral
	// owner is skipped since it does not attack
	vector<Territory*> enemies = allEnemies(p);
	for (int i = 0; i < static_cast<int>(enemies.size()); i++) {
		Player* other = enemies[i]->getPlayer();
		if (other != NULL && dynamic_cast<NeutralPlayerStrategy*>(other->getStrategy()) == NULL) {
			if (p->spendCard(CardType::Diplomacy, engine.getDeck())) {
				p->getOrders()->addOrder(new Negotiate(p, other));
			}
			break;
		}
	}
	cout << p->getName() << " is benevolent and protects its weakest territories" << endl;
}


// NeutralPlayerStrategy

// Default constructor
NeutralPlayerStrategy::NeutralPlayerStrategy() : PlayerStrategy() {
}

// Constructor
NeutralPlayerStrategy::NeutralPlayerStrategy(Player* p) : PlayerStrategy(p) {
}

// Copy constructor
NeutralPlayerStrategy::NeutralPlayerStrategy(const NeutralPlayerStrategy& other) : PlayerStrategy(other) {
}

// Destructor
NeutralPlayerStrategy::~NeutralPlayerStrategy() {
}

// Assignment operator
NeutralPlayerStrategy& NeutralPlayerStrategy::operator=(const NeutralPlayerStrategy& other) {
	if (this != &other) {
		PlayerStrategy::operator=(other);
	}
	return *this;
}

// Print
ostream& operator<<(ostream& out, const NeutralPlayerStrategy& s) {
	out << "Neutral strategy, ";
	const PlayerStrategy& base = s;
	out << base;
	return out;
}

// All own territories
vector<Territory*> NeutralPlayerStrategy::toDefend() {
	return getPlayerOfStrategy()->getTerritories();
}

// Nothing, a neutral player never attacks
vector<Territory*> NeutralPlayerStrategy::toAttack() {
	return vector<Territory*>();
}

// Nothing, a neutral player never attacks
vector<Territory*> NeutralPlayerStrategy::toAttack(string terr) {
	return vector<Territory*>();
}

// Own neighbours of one of the player's territories
vector<Territory*> NeutralPlayerStrategy::toDefend(string terr) {
	Player* p = getPlayerOfStrategy();
	return ownNear(p, findOwn(p, terr));
}

// A neutral player issues no order
void NeutralPlayerStrategy::issueOrder(string orderType, GameEngine& engine) {
	Player* p = getPlayerOfStrategy();
	if (p == NULL) {
		return;
	}
	cout << p->getName() << " is neutral and issues no order" << endl;
}

// If the attacked player is Neutral, it becomes Aggressive. setStrategy() deletes
// the old Neutral strategy, which is not running at this point.
void NeutralPlayerStrategy::reactToAttack(Player* defender) {
	if (defender == NULL) {
		return;
	}
	NeutralPlayerStrategy* neutral = dynamic_cast<NeutralPlayerStrategy*>(defender->getStrategy());
	if (neutral == NULL) {
		return;
	}
	defender->setStrategy(new AggressivePlayerStrategy(defender));
	cout << defender->getName() << " was attacked and changes from Neutral to Aggressive" << endl;
}
