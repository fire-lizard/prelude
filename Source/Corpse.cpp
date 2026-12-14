#include "Corpse.h"
#include "creatures.h"
#include "ZSEngine.h"
#include "ZStexture.h"

void Corpse::Draw()
{
	if(pMesh)
		pMesh->Draw(Engine->Graphics()->GetD3D(),Position.x, Position.y, Position.z, Angle, Scale,Scale,Scale, Frame);
}


Corpse::~Corpse()
{
	//the body kept its creature's pooled sheet; deleting it left a freed node in the pool's
	//used list, and ~TextureGroup at exit then corrupted the heap (crash on closing the game)
	Creature::ReleaseSheet(pTexture);
	pTexture = NULL;
}
		
Corpse::Corpse(Creature *pFrom)
{
	SetTexture(pFrom->GetTexture());
	SetMesh(pFrom->GetMesh());


	if(Engine->GetTextureNum(this->GetTexture()) != -1)
	{

	}
	else
	{
		ZSTexture *pTexture;
		pTexture = new ZSTexture(this->GetTexture()->GetSurface(), Engine->Graphics()->GetD3D(), this->GetTexture()->GetWidth(),this->GetTexture()->GetHeight());
		pFrom->SetTexture(pTexture);
	}
	Frame = Creature::Animations[pFrom->GetData(INDEX_TYPE).Value % 10].GetAnim(DIE)->EndFrame;
	SetAngle(pFrom->GetMyAngle());

	SetScale(pFrom->GetScale());
	SetPosition(pFrom->GetPosition());
}

