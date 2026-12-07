#ifndef PLAYER_H
#define PLAYER_H

#include <iosfwd>
#include <string>
#include <vector>

#include "Map.h"
#include "Cards.h"
#include "Orders.h"
#include "GameEngine.h"
#include "PlayerStrategies.h"

class GameEngine;
class PlayerStrategy;
// A player of the game. A player owns a collection of territories (from Map.h),
// a hand of cards (Hand, from Cards.h) and a list of orders (OrdersList, from
// Orders.h). Every data member is a pointer. The player owns (and deletes) its
// name, its hand, its orders list and its strategy, but the territories belong to the Map, so
// the player only keeps pointers to them and never deletes them.
class Player {

	//methods
	public:
		Player();
		Player(std::string name);
		Player(std::string name, PlayerStrategy* psInput);
		Player(const Player &p);
		~Player();
		Player &operator=(const Player& p);
		friend std::ostream& operator<<(std::ostream& out, const Player& p);

		//getters
		std::string getName() const;
		std::vector<Territory*> getTerritories() const;
		Hand* getHand() const;
		OrdersList* getOrders() const;
		PlayerStrategy* getStrategy();


		// setter
		void setStrategy(PlayerStrategy* newStrat);

		// these methods only delegate to the player's strategy
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);


		void issueOrder(std::string orderType,GameEngine& engine);

		// adding a territory to the player
		void addTerritory(Territory* terr);

		// removing a territory from the player, used when an order changes the owner
		void removeTerritory(Territory* terr);

		// lookups by name for issueOrder, NULL if not found
		std::vector<Territory*> knownTerritories();
		static Territory* findTerritory(const std::vector<Territory*>& inputList, std::string name);
		Player* findPlayer(std::string name);

		// printing a list of territories to the console
		static void printTerritories(const std::vector<Territory*>& inputList);

		// Moves a card of the given type from the hand back to the deck.
		// Returns false (and changes nothing) if the player has no such card.
		bool spendCard(CardType type, Deck* deck);

	// attributes
	private:
		std::string* name;
		std::vector<Territory*>* territoriesOfPlayer;
		Hand* hand;
		OrdersList* ordersOfPlayer;
		PlayerStrategy* ps;
};

#endif // PLAYER_H
