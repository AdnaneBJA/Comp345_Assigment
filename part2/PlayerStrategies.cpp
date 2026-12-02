#include "PlayerStrategies.h"

PlayerStrategy::PlayerStrategy()
	: p(new Player())
	{}

PlayerStrategy::PlayerStrategy(Player* p)
	: p(new Player(*p))
	{}

PlayerStrategy::PlayerStrategy(const PlayerStrategy &ps)
	: p(new Player(*ps.p))
	{}

PlayerStrategy::~PlayerStrategy(){
	delete p;
	p = nullptr;
}

PlayerStrategy& PlayerStrategy::operator=(const PlayerStrategy& ps){

	if(this != &ps){
		*p = *ps.p;
	}
	return *this;
}

std::ostream& operator<<(std::ostream& out, const PlayerStrategy& ps){

	out << "The player of this strategy is: " << ps.p->getName() << std::endl;
	return out;
}

void PlayerStrategy::setPlayerOfStrategy(Player* newPlayer){
	this->p = newPlayer;
}


Player* PlayerStrategy::getPlayerOfStrategy(){
	return p;
}
