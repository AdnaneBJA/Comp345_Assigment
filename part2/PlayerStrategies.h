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

#endif
