

#ifndef PLAYERSTRATEGIES_H_
#define PLAYERSTRATEGIES_H_

#include "Player.h"
#include <iostream>

class PlayerStrategy{

	public:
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
#endif
