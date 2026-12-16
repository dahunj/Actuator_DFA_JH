#pragma once

struct eVision 
{
	enum eName
	{
		// 0:Empty,1:Good, 2:NG, 3:Top Ready, 4: Top Done, 5: Btm Ready, 6 : Btm Done,  9:Init 
		Final = 0,
		B1 = 1,
		AG = 2,
		T1 = 3,
		TG = 4,
		T2 = 5,		
	};
};


struct eBarcode
{
	enum eName
	{
		Load2F = 1,
		Load1F = 2,
		Unload2F = 3,
		Unload1F = 4,
	};
};
