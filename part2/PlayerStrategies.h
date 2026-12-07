#ifndef PLAYERSTRATEGIES_H_
#define PLAYERSTRATEGIES_H_

#include "Player.h"
#include <iostream>
#include <string>
#include <vector>

class GameEngine;

// PlayerStrategy abstract strategy, decides how a player issues orders
class PlayerStrategy{

	public:
		virtual void issueOrder(std::string orderType, GameEngine& engine) =0;
		virtual std::vector<Territory*> toDefend() =0;
		virtual std::vector<Territory*> toAttack() =0;
		virtual std::vector<Territory*> toAttack(std::string terr) =0;
		virtual std::vector<Territory*> toDefend(std::string terr) =0;

		PlayerStrategy();
		PlayerStrategy(Player* p);
		virtual ~PlayerStrategy();
		PlayerStrategy(const PlayerStrategy &ps);
		PlayerStrategy &operator=(const PlayerStrategy& ps);
		friend std::ostream& operator<<(std::ostream& out, const PlayerStrategy& ps);

		void setPlayerOfStrategy(Player* newPlayer);
		Player* getPlayerOfStrategy();

		// New strategy of the same kind as s for the given player, NULL if s is NULL
		static PlayerStrategy* copyFor(const PlayerStrategy* s, Player* owner);

	private:
		Player* p;
};

// Aggressive computer player, puts everything on its strongest territory and attacks from it
class AggressivePlayerStrategy : public PlayerStrategy {

	public:
		AggressivePlayerStrategy();
		AggressivePlayerStrategy(Player* p);
		AggressivePlayerStrategy(const AggressivePlayerStrategy& other);
		~AggressivePlayerStrategy();
		AggressivePlayerStrategy& operator=(const AggressivePlayerStrategy& other);
		friend std::ostream& operator<<(std::ostream& out, const AggressivePlayerStrategy& s);

		void issueOrder(std::string orderType, GameEngine& engine);
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);

	private:
		Territory* strongest();
};

// Cheater computer player, takes every enemy territory next to its own, once per turn
class CheaterPlayerStrategy : public PlayerStrategy {

	public:
		CheaterPlayerStrategy();
		CheaterPlayerStrategy(Player* p);
		CheaterPlayerStrategy(const CheaterPlayerStrategy& other);
		~CheaterPlayerStrategy();
		CheaterPlayerStrategy& operator=(const CheaterPlayerStrategy& other);
		friend std::ostream& operator<<(std::ostream& out, const CheaterPlayerStrategy& s);

		void issueOrder(std::string orderType, GameEngine& engine);
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);
};

// Human player, every decision (order type, armies, territories, target player)
// is asked to the user on the console
class HumanPlayerStrategy : public PlayerStrategy {

	public:
		HumanPlayerStrategy();
		HumanPlayerStrategy(Player* p);
		HumanPlayerStrategy(const HumanPlayerStrategy& other);
		~HumanPlayerStrategy();
		HumanPlayerStrategy& operator=(const HumanPlayerStrategy& other);
		friend std::ostream& operator<<(std::ostream& out, const HumanPlayerStrategy& s);

		void issueOrder(std::string orderType, GameEngine& engine);
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);

	private:
		// Creates one order of the given type from the user's answers, false if the user stopped typing
		bool issueOneOrder(std::string orderType, GameEngine& engine);
};

// Benevolent computer player, protects its weakest territories and never attacks
class BenevolentPlayerStrategy : public PlayerStrategy {

	public:
		BenevolentPlayerStrategy();
		BenevolentPlayerStrategy(Player* p);
		BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other);
		~BenevolentPlayerStrategy();
		BenevolentPlayerStrategy& operator=(const BenevolentPlayerStrategy& other);
		friend std::ostream& operator<<(std::ostream& out, const BenevolentPlayerStrategy& s);

		void issueOrder(std::string orderType, GameEngine& engine);
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);
};

// Neutral computer player, never issues an order. When one of its territories is
// attacked (Advance battle or Bomb), the player becomes Aggressive.
class NeutralPlayerStrategy : public PlayerStrategy {

	public:
		NeutralPlayerStrategy();
		NeutralPlayerStrategy(Player* p);
		NeutralPlayerStrategy(const NeutralPlayerStrategy& other);
		~NeutralPlayerStrategy();
		NeutralPlayerStrategy& operator=(const NeutralPlayerStrategy& other);
		friend std::ostream& operator<<(std::ostream& out, const NeutralPlayerStrategy& s);

		void issueOrder(std::string orderType, GameEngine& engine);
		std::vector<Territory*> toDefend();
		std::vector<Territory*> toAttack();
		std::vector<Territory*> toAttack(std::string terr);
		std::vector<Territory*> toDefend(std::string terr);

		// Called by the attacking orders. If the defender is Neutral, it gets an
		// Aggressive strategy (the player deletes its Neutral strategy).
		static void reactToAttack(Player* defender);
};

#endif
