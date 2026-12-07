#include "Player.h"
#include "PlayerStrategies.h"

#include <algorithm>
#include <iostream>


// default constructor: a player with a default name, no territories, an empty
// hand and an empty list of orders
Player::Player()
	: name(new std::string("Unnamed player")),
	  territoriesOfPlayer(new std::vector<Territory*>()),
	  hand(new Hand()),
	  ordersOfPlayer(new OrdersList())
	  {
	   ps = new HumanPlayerStrategy(this);
	  }

// constructor: a player with the given name, no territories, an empty hand and
// an empty list of orders
Player::Player(std::string n)
	: name(new std::string(n)),
	  territoriesOfPlayer(new std::vector<Territory*>()),
	  hand(new Hand()),
	  ordersOfPlayer(new OrdersList())
	{
	  ps = new HumanPlayerStrategy(this);
	}

// new parameterized constructor with the player strategy
Player::Player(std::string n, PlayerStrategy* psInput)
	: name(new std::string(n)),
	  territoriesOfPlayer(new std::vector<Territory*>()),
	  hand(new Hand()),
	  ordersOfPlayer(new OrdersList())
	{
	 ps = psInput;
	 if (ps != nullptr) {
		ps->setPlayerOfStrategy(this);
	 }
	}

// copy constructor: deep-copies the name, the hand and the orders (Hand and
// OrdersList copy their cards and orders) and gives the copy its own strategy
// of the same kind. The territory pointers are copied as-is because the Map
// owns the territories.
Player::Player(const Player& p)
	: name(new std::string(*p.name)),
	  territoriesOfPlayer(new std::vector<Territory*>(*p.territoriesOfPlayer)),
	  hand(new Hand(*p.hand)),
	  ordersOfPlayer(new OrdersList(*p.ordersOfPlayer))
	{
	ps = PlayerStrategy::copyFor(p.ps, this);
	}

// destructor: deletes what the player owns (name, territory list, hand,
// orders and strategy). The territories themselves belong to the Map and are not deleted.
Player::~Player() {

	delete name;
	delete territoriesOfPlayer;
	delete hand;
	delete ordersOfPlayer;
	delete ps;

	ps = nullptr;

	name = nullptr;
	territoriesOfPlayer = nullptr;
	hand = nullptr;
	ordersOfPlayer = nullptr;
}

// assignment operator: copies the other player's values into this player's own
// memory, like the copy constructor (Hand and OrdersList do the deep copies)
Player& Player::operator=(const Player& p) {

	if (this != &p) {
		*name = *p.name;
		*territoriesOfPlayer = *p.territoriesOfPlayer;
		*hand = *p.hand;
		*ordersOfPlayer = *p.ordersOfPlayer;
		setStrategy(PlayerStrategy::copyFor(p.ps, this));
	}

	return *this;
}

// insertion operator overload: prints the player's name, territories, hand and orders
std::ostream& operator<<(std::ostream& out, const Player& p) {

	out << "Player " << *p.name << std::endl;
	out << "  Territories:";
	for (Territory* terr: *p.territoriesOfPlayer) {
		out << " " << terr->getName() << "(" << terr->getArmies() << ")";
	}
	out << std::endl;
	out << "  " << *p.hand << std::endl;
	out << "  Orders:" << std::endl << *p.ordersOfPlayer;
	return out;
}

// getter of the player's name
std::string Player::getName() const {
	return *name;
}

// getter of the player's territories
std::vector<Territory*> Player::getTerritories() const {
	return *territoriesOfPlayer;
}

// getter of the player's hand of cards
Hand* Player::getHand() const {
	return hand;
}

// getter of the player's list of orders
OrdersList* Player::getOrders() const {
	return ordersOfPlayer;
}

// the territories the player wants to defend, decided by its strategy
std::vector<Territory*> Player::toDefend() {
	if (ps == nullptr) {
		return std::vector<Territory*>();
	}
	return ps->toDefend();
}

// own neighbours of one of the player's territories, decided by its strategy
std::vector<Territory*> Player::toDefend(std::string nameOrigin) {
	if (ps == nullptr) {
		return std::vector<Territory*>();
	}
	return ps->toDefend(nameOrigin);
}

// the enemy territories the player wants to attack, decided by its strategy
std::vector<Territory*> Player::toAttack() {
	if (ps == nullptr) {
		return std::vector<Territory*>();
	}
	return ps->toAttack();
}

// enemy neighbours of one of the player's territories, decided by its strategy
std::vector<Territory*> Player::toAttack(std::string nameOrigin) {
	if (ps == nullptr) {
		return std::vector<Territory*>();
	}
	return ps->toAttack(nameOrigin);
}

// creates orders and adds them to the player's list; how they are chosen is
// decided by the player's strategy (the user for a human player)
void Player::issueOrder(std::string orderType, GameEngine& engine) {
	if (ps == nullptr) {
		std::cout << *name << " has no strategy and cannot issue orders" << std::endl;
		return;
	}
	ps->issueOrder(orderType, engine);
}

// this method adds a territory to a player and sets the territory's owner to this player
void Player::addTerritory(Territory* terr) {

	territoriesOfPlayer->push_back(terr);
	terr->setPlayer(this);
}

// removing a territory from the player, the territory itself belongs to the Map
void Player::removeTerritory(Territory* terr) {

	for (size_t i = 0; i < territoriesOfPlayer->size(); i++) {
		if ((*territoriesOfPlayer)[i] == terr) {
			territoriesOfPlayer->erase(territoriesOfPlayer->begin() + i);
			return;
		}
	}
}

// every territory reachable from the player's territories through neighbours,
// the map is a connected graph so this is the whole map
std::vector<Territory*> Player::knownTerritories() {

	std::vector<Territory*> found = *territoriesOfPlayer;
	for (size_t i = 0; i < found.size(); i++) {
		for (Territory* neighbour: found[i]->getNeighbors()) {
			if (std::find(found.begin(), found.end(), neighbour) == found.end()) {
				found.push_back(neighbour);
			}
		}
	}
	return found;
}

// finding a territory by name in a list, NULL if it is not there
Territory* Player::findTerritory(const std::vector<Territory*>& inputList, std::string name) {

	for (Territory* terr: inputList) {
		if (terr->getName() == name) {
			return terr;
		}
	}
	return NULL;
}

// finding a player by name among the owners of the known territories, NULL if not found
Player* Player::findPlayer(std::string name) {

	for (Territory* terr: knownTerritories()) {
		if (terr->getPlayer() != NULL && terr->getPlayer()->getName() == name) {
			return terr->getPlayer();
		}
	}
	return NULL;
}

// print a list of territories with their armies
void Player::printTerritories(const std::vector<Territory*>& inputList) {

	for (Territory* terr: inputList) {
		std::cout << terr->getName() << ", armies: " << terr->getArmies() <<std::endl;
	}
}

// Moves the first card of the given type from the hand back to the deck.
bool Player::spendCard(CardType type, Deck* deck) {
    for (Card* card : hand->getCards()) {   // getCards() returns a copy, so changing the hand inside is safe
        if (card->getType() == type) {
            hand->removeCard(card);         // out of the hand (not deleted)
            deck->addCard(card);            // back into the deck
            return true;
        }
    }
    return false;
}


// getter of the player's strategy
PlayerStrategy* Player::getStrategy(){
	return ps;
}

// setter of the player's strategy, the strategy can change during play. The
// player owns its strategy, so the old one is deleted.
void Player::setStrategy(PlayerStrategy* newStrat){
	if (newStrat == ps) {
		return;
	}
	delete ps;
	ps = newStrat;
	if (ps != nullptr) {
		ps->setPlayerOfStrategy(this);
	}
}
