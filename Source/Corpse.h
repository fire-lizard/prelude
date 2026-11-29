#ifndef CORPSE_H
#define CORPSE_H

#include "Objects.h"

class Creature;

class Corpse : public Object
{
private:


public:

	void Draw();
		
	Corpse(Creature *pFrom);
	// A death leftover with no creature behind it (the blood decal). Being a Corpse is what lets
	// World::LoadGame find and remove it: regions persist across loads and are not in the save.
	Corpse() {}

	~Corpse();
};


#endif
